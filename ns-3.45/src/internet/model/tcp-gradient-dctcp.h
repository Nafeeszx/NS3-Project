/*
 * Copyright (c) 2017 NITK Surathkal
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Shravya K.S. <shravya.ks0@gmail.com>
 *
 */

#ifndef TCP_GRADIENT_DCTCP_H
#define TCP_GRADIENT_DCTCP_H

#include "tcp-congestion-ops.h"

#include "ns3/traced-callback.h"

#include "tcp-dctcp.h"

namespace ns3
{

/**
 * @ingroup tcp
 *
 * @brief An implementation of DCTCP. This model implements all of the
 * endpoint capabilities mentioned in the DCTCP SIGCOMM paper.  Note that
 * this model presently will not do any fallback to RFC 5681 congestion
 * avoidance as specified in RFC 8257 Section 3.5, so it should only be
 * used in a simulation that does not involve packet loss.
 */

class TcpGradientDctcp : public TcpDctcp
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();

    /**
     * Create an unbound tcp socket.
     */
    TcpGradientDctcp();

    /**
     * @brief Copy constructor
     * @param sock the object to copy
     */
    TcpGradientDctcp(const TcpGradientDctcp& sock);

    /**
     * @brief Destructor
     */
    ~TcpGradientDctcp() override;

    // Documented in base class
    std::string GetName() const override;

    /**
     * TracedCallback signature for DCTCP update of congestion state
     *
     * @param [in] bytesAcked Bytes acked in this observation window
     * @param [in] bytesMarked Bytes marked in this observation window
     * @param [in] alpha New alpha (congestion estimate) value
     */
    typedef void (*CongestionEstimateTracedCallback)(uint32_t bytesAcked,
                                                     uint32_t bytesMarked,
                                                     double alpha);

    /**
     * TracedCallback signature to observe gradient behavior.
     *
     * @param [in] gradientGain Configured gradient gain (K)
     * @param [in] alpha Current alpha after update
     * @param [in] lastAlpha Previous alpha (from prior window)
     * @param [in] deltaAlpha alpha - lastAlpha
     */
    typedef void (*GradientDebugTracedCallback)(double gradientGain,
                                                double alpha,
                                                double lastAlpha,
                                                double deltaAlpha);

    // Documented in base class
    uint32_t GetSsThresh(Ptr<const TcpSocketState> tcb, uint32_t bytesInFlight) override;
    Ptr<TcpCongestionOps> Fork() override;
    void PktsAcked(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked, const Time& rtt) override;

  private:

    double m_gradientGain; // The K value in the equation
    double m_lastAlpha; // store alpha from the previous RTT
    /**
     * @brief Callback pointer for congestion state update
     */
    TracedCallback<uint32_t, uint32_t, double> m_traceCongestionEstimate;

    /**
     * @brief Callback pointer for observing gradient-related state.
     */
    TracedCallback<double, double, double, double> m_traceGradientDebug;
};

} // namespace ns3

#endif /* TCP_GRADIENT_DCTCP_H */
