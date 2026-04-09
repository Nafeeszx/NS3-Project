/*
 * Copyright (c) 2017 NITK Surathkal
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Shravya K.S. <shravya.ks0@gmail.com>
 *
 */


#include "tcp-gradient-dctcp.h"
#include "tcp-dctcp.h"

#include "tcp-socket-state.h"

#include "ns3/abort.h"
#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("TcpGradientDctcp");

NS_OBJECT_ENSURE_REGISTERED(TcpGradientDctcp);

TypeId
TcpGradientDctcp::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::TcpGradientDctcp")
            .SetParent<TcpDctcp>()
            .AddConstructor<TcpGradientDctcp>()
            .SetGroupName("Internet")
            // CHANGED: 
            .AddAttribute ("GradientGain",
                          "The gain factor K for the gradient logic.",
                          DoubleValue (1.0), // default K = 1.0
                          MakeDoubleAccessor (&TcpGradientDctcp::m_gradientGain),
                          MakeDoubleChecker<double> ());

    tid.AddTraceSource("GradientDebug",
                       "Reports GradientGain and alpha/lastAlpha/deltaAlpha when alpha is updated",
                       MakeTraceSourceAccessor(&TcpGradientDctcp::m_traceGradientDebug),
                       "ns3::TcpGradientDctcp::GradientDebugTracedCallback");
    return tid;
}

std::string
TcpGradientDctcp::GetName() const
{
    return "TcpGradientDctcp";
}

TcpGradientDctcp::TcpGradientDctcp()
  : TcpDctcp (),        // This initializes all the parent variables (alpha, g, ecn, etc.)
    m_gradientGain (1.0),
    m_lastAlpha (0.0)
{
  NS_LOG_FUNCTION (this);
}

TcpGradientDctcp::TcpGradientDctcp(const TcpGradientDctcp& sock)
  : TcpDctcp (sock),    // This copies all the parent variables
    m_gradientGain (sock.m_gradientGain),
    m_lastAlpha (sock.m_lastAlpha)
{
  NS_LOG_FUNCTION (this);
}

TcpGradientDctcp::~TcpGradientDctcp()
{
    NS_LOG_FUNCTION(this);
}

Ptr<TcpCongestionOps>
TcpGradientDctcp::Fork()
{
    NS_LOG_FUNCTION(this);
    return CopyObject<TcpGradientDctcp>(this);
}


// Step 9, Section 3.3 of RFC 8257.  GetSsThresh() is called upon
// entering the CWR state, and then later, when CWR is exited,
// cwnd is set to ssthresh (this value).  bytesInFlight is ignored.
uint32_t
TcpGradientDctcp::GetSsThresh(Ptr<const TcpSocketState> tcb, uint32_t bytesInFlight)
{
    NS_LOG_FUNCTION(this << tcb << bytesInFlight);

    double deltaAlpha = m_alpha - m_lastAlpha;

    double factor = m_alpha;

    // If Delta > 0: Congestion is rapidly increasing -> Reduce window aggressively
    if (deltaAlpha > 0)
    {
        // Factor = alpha_new + Delta * K
        factor = m_alpha + (deltaAlpha * m_gradientGain);
    }
    // Else: If Delta <= 0, we stick with the standard factor (m_alpha)

    // Mathematical safety: Factor must be between 0.0 and 1.0
    if (factor > 1.0) factor = 1.0;
    if (factor < 0.0) factor = 0.0;

    // Formula: cwnd * (1 - Factor / 2)
    uint32_t ssthresh = static_cast<uint32_t>(tcb->m_cWnd * (1.0 - factor / 2.0));

    // Standard TCP Safety: Never drop below 2 * SegmentSize (MSS)
    return std::max (2 * tcb->m_segmentSize, ssthresh);
}

void
TcpGradientDctcp::PktsAcked(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked, const Time& rtt)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked << rtt);

    m_ackedBytesTotal += segmentsAcked * tcb->m_segmentSize;

    if (tcb->m_ecnState == TcpSocketState::ECN_ECE_RCVD)
    {
        m_ackedBytesEcn += segmentsAcked * tcb->m_segmentSize;
    }

    if (!m_nextSeqFlag)
    {
        m_nextSeq = tcb->m_nextTxSequence;
        m_nextSeqFlag = true;
    }

    // Check if the current "Window" of data has been fully ACKed
    if (tcb->m_lastAckedSeq >= m_nextSeq)
    {
        double bytesEcn = 0.0; 
        if (m_ackedBytesTotal > 0)
        {
            bytesEcn = static_cast<double>(m_ackedBytesEcn * 1.0 / m_ackedBytesTotal);
        }

        m_lastAlpha = m_alpha;

        m_alpha = (1.0 - m_g) * m_alpha + m_g * bytesEcn;

        // Trace to validate that GradientGain is taking effect and observe deltaAlpha.
        m_traceGradientDebug(m_gradientGain, m_alpha, m_lastAlpha, (m_alpha - m_lastAlpha));

        m_traceCongestionEstimate(m_ackedBytesEcn, m_ackedBytesTotal, m_alpha);
        NS_LOG_INFO(this << "bytesEcn " << bytesEcn << ", m_alpha " << m_alpha);
        
        Reset(tcb);
    }
}

} // namespace ns3
