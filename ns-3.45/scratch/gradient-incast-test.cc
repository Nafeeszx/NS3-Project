#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/traffic-control-module.h"
#include "ns3/flow-monitor-module.h"
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("GradientIncastTest");

// Global file stream to save our data
std::ofstream queueFile;

// This function fires automatically every time the queue size changes
void QueueLengthTracer (uint32_t oldVal, uint32_t newVal)
{
    if (queueFile.is_open())
    {
        queueFile << Simulator::Now ().GetSeconds () << " " << newVal << "\n";
    }
}

int main (int argc, char *argv[])
{
    uint32_t nSenders = 10; 
    std::string tcpVariant = "ns3::TcpDctcp"; // Defaulting to standard DCTCP first
    double gradientGain = 1.0;

    CommandLine cmd;
    cmd.AddValue ("nSenders", "Number of sender nodes (workers)", nSenders);
    cmd.AddValue ("tcpVariant", "TCP variant to use (e.g., ns3::TcpDctcp or ns3::TcpGradientDctcp)", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    // Format a safe filename based on the protocol and K value
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_'); 
    std::string filename = "queue_" + safeName + "_K" + std::to_string(gradientGain).substr(0,3) + ".txt";
    
    queueFile.open(filename);
    if (!queueFile.is_open()) {
        std::cerr << "Error: Cannot open file " << filename << " for writing." << std::endl;
        return 1;
    }

    // Tell ns-3 which TCP version to use globally
    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));

    // If new protocol is used, custom K value is set
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    // Creating the physical machines
    NodeContainer senders;
    senders.Create (nSenders);

    NodeContainer switchNode;
    switchNode.Create (1);

    NodeContainer receiver;
    receiver.Create (1);

    std::cout << "Simulation Setup:" << std::endl;
    std::cout << "- Senders: " << nSenders << std::endl;
    std::cout << "- TCP Variant: " << tcpVariant << std::endl;
    std::cout << "- Gradient Gain (K): " << gradientGain << std::endl;
    std::cout << "- Data File: " << filename << std::endl;
    std::cout << "---------------------------------" << std::endl;

    // Gives all the nodes TCP/IP capabilities
    InternetStackHelper internet;
    internet.Install (senders);
    internet.Install (switchNode);
    internet.Install (receiver);

    // DCTCP requires ECN marking at the switch. 
    Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
    Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (20)); 
    Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (20));
    // Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("300p"));

    // 1Gbps links (matching the CDF figure you provided) with low delay
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("10Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("10us"));

    // Traffic Control Helper to install our ECN-enabled queue
    TrafficControlHelper tch;
    tch.SetRootQueueDisc ("ns3::RedQueueDisc");

    // Connect each sender to the switch
    std::vector<NetDeviceContainer> senderSwitchDevices(nSenders);
    Ipv4AddressHelper ipv4;
    std::vector<Ipv4InterfaceContainer> senderInterfaces(nSenders);

    for (uint32_t i = 0; i < nSenders; ++i)
    {
        senderSwitchDevices[i] = p2p.Install (senders.Get (i), switchNode.Get (0));
        std::ostringstream subnet;
        subnet << "10.1." << i + 1 << ".0";
        ipv4.SetBase (subnet.str ().c_str (), "255.255.255.0");
        senderInterfaces[i] = ipv4.Assign (senderSwitchDevices[i]);
    }

    // Connect the switch to the receiver (This is the Bottleneck Link)
    NetDeviceContainer switchReceiverDevices;
    switchReceiverDevices = p2p.Install (switchNode.Get (0), receiver.Get (0));

    // Install the ECN queue ONLY on the switch port facing the receiver
    QueueDiscContainer qdContainer = tch.Install (switchReceiverDevices.Get (0)); 

    // ---> ADDED: Connect the Tracer to the bottleneck QueueDisc <---
    qdContainer.Get(0)->TraceConnectWithoutContext("PacketsInQueue", MakeCallback(&QueueLengthTracer));

    // Assign IP for the bottleneck link
    ipv4.SetBase ("10.2.1.0", "255.255.255.0");
    Ipv4InterfaceContainer receiverInterfaces = ipv4.Assign (switchReceiverDevices);

    // Build routing tables
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    uint16_t port = 50000;

    Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
    PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
    ApplicationContainer sinkApp = sinkHelper.Install (receiver.Get (0));

    sinkApp.Start (Seconds (0.0)); 
    sinkApp.Stop (Seconds (10.0));
    
    Ipv4Address receiverIp = receiverInterfaces.GetAddress (1);
    Address sinkAddress (InetSocketAddress (receiverIp, port));

    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    sourceHelper.SetAttribute ("MaxBytes", UintegerValue (500000));
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < nSenders; ++i)
    {
        sourceApps.Add (sourceHelper.Install (senders.Get (i)));
    }

    sourceApps.Start (Seconds (1.0));
    sourceApps.Stop (Seconds (10.0));

    FlowMonitorHelper flowmonHelper;
    Ptr<FlowMonitor> monitor = flowmonHelper.InstallAll ();

    std::cout << "Starting Simulation..." << std::endl;

    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    monitor->CheckForLostPackets ();
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats ();

    uint32_t totalTxPackets = 0;
    uint32_t totalRxPackets = 0;
    uint32_t totalLostPackets = 0;

    for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator i = stats.begin (); i != stats.end (); ++i)
    {
        totalTxPackets += i->second.txPackets;
        totalRxPackets += i->second.rxPackets;
        totalLostPackets += i->second.lostPackets;
    }

    std::cout << "\n======================================" << std::endl;
    std::cout << "         SIMULATION RESULTS           " << std::endl;
    std::cout << "======================================" << std::endl;
    std::cout << "Protocol: " << tcpVariant << std::endl;
    std::cout << "Total Packets Lost:     " << totalLostPackets << std::endl;
    std::cout << "======================================" << std::endl;

    Simulator::Destroy ();
    queueFile.close();

    return 0;
}