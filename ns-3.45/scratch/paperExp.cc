#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/traffic-control-module.h"
#include "ns3/flow-monitor-module.h"
#include <fstream>
#include <string>
#include <algorithm>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("LongLivedQueueTest");

std::ofstream queueFile;

// Fires every time the queue size changes
void QueueLengthTracer (uint32_t oldVal, uint32_t newVal)
{
    if (queueFile.is_open())
    {
        queueFile << Simulator::Now ().GetSeconds () << " " << newVal << "\n";
    }
}

int main (int argc, char *argv[])
{
    uint32_t nSenders = 4; // 2 senders is enough to saturate a 1Gbps link
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double gradientGain = 1.0;
    double duration = 4.0; // 10 seconds of long-lived flows

    CommandLine cmd;
    cmd.AddValue ("nSenders", "Number of sender nodes", nSenders);
    cmd.AddValue ("tcpVariant", "TCP variant to use (e.g., ns3::TcpNewReno, ns3::TcpDctcp, ns3::TcpGradientDctcp)", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    // Format output file name safely
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "longlived_queue_" + safeName + ".txt";
    queueFile.open(filename);

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    NodeContainer senders, switchNode, receiver;
    senders.Create (nSenders);
    switchNode.Create (1);
    receiver.Create (1);

    InternetStackHelper internet;
    internet.Install (senders);
    internet.Install (switchNode);
    internet.Install (receiver);

    TrafficControlHelper tch;

    // As per the paper: Standard TCP uses Drop-Tail. DCTCP uses ECN marking.
    if (tcpVariant == "ns3::TcpDctcp" || tcpVariant == "ns3::TcpGradientDctcp") 
    {
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
        Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (20)); // K = 20
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (20));
        Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("1000p"));
        tch.SetRootQueueDisc ("ns3::RedQueueDisc");
    } 
    else 
    {
        // Standard TCP (like TcpNewReno) operates in standard drop-tail mode
        tch.SetRootQueueDisc ("ns3::FifoQueueDisc", "MaxSize", StringValue ("4MB"));
    }

    // 1Gbps links connecting machines to the Triumph switch
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("50us"));

    Ipv4AddressHelper ipv4;
    std::vector<NetDeviceContainer> senderSwitchDevices(nSenders);
    for (uint32_t i = 0; i < nSenders; ++i)
    {
        senderSwitchDevices[i] = p2p.Install (senders.Get (i), switchNode.Get (0));
        std::ostringstream subnet;
        subnet << "10.1." << i + 1 << ".0";
        ipv4.SetBase (subnet.str ().c_str (), "255.255.255.0");
        ipv4.Assign (senderSwitchDevices[i]);
    }

    // Bottleneck Link (Switch to Receiver)
    NetDeviceContainer switchReceiverDevices = p2p.Install (switchNode.Get (0), receiver.Get (0));
    
    // Install the queue and attach the tracer
    QueueDiscContainer qdContainer = tch.Install (switchReceiverDevices.Get (0)); 
    qdContainer.Get(0)->TraceConnectWithoutContext("PacketsInQueue", MakeCallback(&QueueLengthTracer));

    ipv4.SetBase ("10.2.1.0", "255.255.255.0");
    Ipv4InterfaceContainer receiverInterfaces = ipv4.Assign (switchReceiverDevices);
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    uint16_t port = 50000;
    Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
    PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
    ApplicationContainer sinkApp = sinkHelper.Install (receiver.Get (0));

    sinkApp.Start (Seconds (0.0)); 
    sinkApp.Stop (Seconds (duration + 1.0));
    
    Ipv4Address receiverIp = receiverInterfaces.GetAddress (1);
    Address sinkAddress (InetSocketAddress (receiverIp, port));

    // Long-lived flows (BulkSend sends as fast as possible continuously)
    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < nSenders; ++i)
    {
        sourceApps.Add (sourceHelper.Install (senders.Get (i)));
    }

    sourceApps.Start (Seconds (0.1));
    sourceApps.Stop (Seconds (duration));

    FlowMonitorHelper flowmonHelper;
    Ptr<FlowMonitor> monitor = flowmonHelper.InstallAll ();

    std::cout << "Running Long-Lived Flow Queue Test for " << duration << " seconds..." << std::endl;

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    // Calculate and print throughput to verify the 0.95Gbps claim
    monitor->CheckForLostPackets ();
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats ();
    uint64_t totalRxBytes = 0;
    for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator i = stats.begin (); i != stats.end (); ++i)
    {
        totalRxBytes += i->second.rxBytes;
    }

    double activeTime = duration - 0.1;
    double throughputGbps = (totalRxBytes * 8.0) / (activeTime * 1e9);

    std::cout << "--------------------------------------" << std::endl;
    std::cout << "Protocol:   " << tcpVariant << std::endl;
    std::cout << "Throughput: " << throughputGbps << " Gbps" << std::endl;
    std::cout << "Data saved: " << filename << std::endl;
    std::cout << "--------------------------------------" << std::endl;

    queueFile.close();
    Simulator::Destroy ();

    return 0;
}