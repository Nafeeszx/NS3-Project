#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/traffic-control-module.h"
#include "ns3/flow-monitor-module.h"
#include <fstream>
#include <string>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("ThroughputVsK");

int main (int argc, char *argv[])
{
    uint32_t k_threshold = 20; 
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double duration = 5.0; // 5 seconds is plenty for steady-state 10Gbps

    CommandLine cmd;
    cmd.AddValue ("K", "Switch ECN marking threshold (packets)", k_threshold);
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.Parse (argc, argv);

    // Format output file name based on protocol
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "throughput_" + safeName + ".txt";

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));

    NodeContainer senders, switchNode, receiver;
    senders.Create (2); // 2 long-lived flows to ensure full link saturation
    switchNode.Create (1);
    receiver.Create (1);

    InternetStackHelper internet;
    internet.Install (senders);
    internet.Install (switchNode);
    internet.Install (receiver);

    // If using standard TCP, we disable ECN to simulate standard DropTail behavior.
    // If DCTCP, we enable ECN and set the step-threshold to K.
    if (tcpVariant == "ns3::TcpNewReno" || tcpVariant == "ns3::TcpCubic") {
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (false));
    } else {
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
    }
    
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
    Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (k_threshold)); 
    Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (k_threshold));
    // Provide a large buffer so we don't drop packets, relying only on ECN marks
    Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("2000p"));

    // 10 Gbps links (as per Figure 14)
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("10us"));

    TrafficControlHelper tch;
    tch.SetRootQueueDisc ("ns3::RedQueueDisc");

    Ipv4AddressHelper ipv4;
    std::vector<NetDeviceContainer> senderSwitchDevices(2);
    for (uint32_t i = 0; i < 2; ++i)
    {
        senderSwitchDevices[i] = p2p.Install (senders.Get (i), switchNode.Get (0));
        std::ostringstream subnet;
        subnet << "10.1." << i + 1 << ".0";
        ipv4.SetBase (subnet.str ().c_str (), "255.255.255.0");
        ipv4.Assign (senderSwitchDevices[i]);
    }

    NetDeviceContainer switchReceiverDevices;
    switchReceiverDevices = p2p.Install (switchNode.Get (0), receiver.Get (0));
    tch.Install (switchReceiverDevices.Get (0)); // Queue on bottleneck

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

    // BulkSend without 'MaxBytes' means it will send infinitely for the duration
    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < 2; ++i)
    {
        sourceApps.Add (sourceHelper.Install (senders.Get (i)));
    }

    sourceApps.Start (Seconds (0.1));
    sourceApps.Stop (Seconds (duration));

    FlowMonitorHelper flowmonHelper;
    Ptr<FlowMonitor> monitor = flowmonHelper.InstallAll ();

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    monitor->CheckForLostPackets ();
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats ();

    uint64_t totalRxBytes = 0;
    for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator i = stats.begin (); i != stats.end (); ++i)
    {
        totalRxBytes += i->second.rxBytes;
    }

    // Calculate throughput in Gigabits per second (Gbps)
    // The active simulation time of traffic is from 0.1s to 'duration'
    double activeTime = duration - 0.1;
    double throughputGbps = (totalRxBytes * 8.0) / (activeTime * 1e9);

    std::cout << "K: " << k_threshold << " | Throughput: " << throughputGbps << " Gbps" << std::endl;

    // Append to file automatically
    std::ofstream outFile;
    outFile.open(filename, std::ios_base::app); // append mode
    if (outFile.is_open()) {
        outFile << k_threshold << " " << throughputGbps << "\n";
        outFile.close();
    }

    Simulator::Destroy ();
    return 0;
}