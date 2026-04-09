#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"

#include "ns3/traffic-control-module.h"
#include <vector>

#include "ns3/flow-monitor-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("GradientIncastTest");

#include <fstream>

// Global file stream to save our data
std::ofstream queueFile;

// This function fires automatically every time the queue size changes
void QueueLengthTracer (uint32_t oldVal, uint32_t newVal)
{
    queueFile << Simulator::Now ().GetSeconds () << " " << newVal << "\n";
}

int main (int argc, char *argv[])
{

    uint32_t nSenders = 10; 
    std::string tcpVariant = "ns3::TcpGradientDctcp"; 
    double gradientGain = 1.0;

    CommandLine cmd;
    cmd.AddValue ("nSenders", "Number of sender nodes (workers)", nSenders);
    cmd.AddValue ("tcpVariant", "TCP variant to use (e.g., ns3::TcpDctcp or ns3::TcpGradientDctcp)", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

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
    std::cout << "---------------------------------" << std::endl;

    // Gives all the nodes TCP/IP capabilities
    InternetStackHelper internet;
    internet.Install (senders);
    internet.Install (switchNode);
    internet.Install (receiver);

    // DCTCP requires ECN marking at the switch. 
    // RED queue configured as a step-function marker (MinTh = MaxTh).
    Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
    // Mark packets if queue > 20
    Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (20)); 
    Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (20));
    Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("300p"));

    // 10 Gbps links with very low delay (Data Center conditions)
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
        // Create the physical link
        senderSwitchDevices[i] = p2p.Install (senders.Get (i), switchNode.Get (0));
        
        // Assign IP addresses (a different subnet for each link, e.g., 10.1.1.0, 10.1.2.0...)
        std::ostringstream subnet;
        subnet << "10.1." << i + 1 << ".0";
        ipv4.SetBase (subnet.str ().c_str (), "255.255.255.0");
        senderInterfaces[i] = ipv4.Assign (senderSwitchDevices[i]);
    }

    // Connect the switch to the receiver (This is the Bottleneck Link)
    NetDeviceContainer switchReceiverDevices;
    switchReceiverDevices = p2p.Install (switchNode.Get (0), receiver.Get (0));

    // Install the ECN queue ONLY on the switch port facing the receiver
    // This ensures packets pile up here and get ECN marked when all senders fire at once
    tch.Install (switchReceiverDevices.Get (0)); 

    // Assign IP for the bottleneck link
    ipv4.SetBase ("10.2.1.0", "255.255.255.0");
    Ipv4InterfaceContainer receiverInterfaces = ipv4.Assign (switchReceiverDevices);

    // Build routing tables
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    std::cout << "Network Topology built successfully!" << std::endl;

    uint16_t port = 50000;

    // The receiver listens for incoming data from all senders
    Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
    PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
    ApplicationContainer sinkApp = sinkHelper.Install (receiver.Get (0));

    sinkApp.Start (Seconds (0.0)); // Receiver starts listening immediately
    sinkApp.Stop (Seconds (10.0));

    
    // the receiver's IP address ask the senders where to aim. the receiver is node 1 on the switchReceiverDevices link.
    Ipv4Address receiverIp = receiverInterfaces.GetAddress (1);
    Address sinkAddress (InetSocketAddress (receiverIp, port));

    // Send a bulk burst of TCP data (simulating a query response)
    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    sourceHelper.SetAttribute ("MaxBytes", UintegerValue (500000));
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < nSenders; ++i)
    {
        sourceApps.Add (sourceHelper.Install (senders.Get (i)));
    }

    // synchronized burst
    sourceApps.Start (Seconds (1.0));
    sourceApps.Stop (Seconds (10.0));

    // --- DATA COLLECTION (FLOWMONITOR) ---
    FlowMonitorHelper flowmonHelper;
    Ptr<FlowMonitor> monitor = flowmonHelper.InstallAll ();

    std::cout << "Starting Simulation..." << std::endl;

    // --- RUN SIMULATION ---
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // --- PRINT RESULTS ---
    monitor->CheckForLostPackets ();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier> (flowmonHelper.GetClassifier ());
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
    std::cout << "Senders:  " << nSenders << std::endl;
    std::cout << "Total Packets Sent:     " << totalTxPackets << std::endl;
    std::cout << "Total Packets Received: " << totalRxPackets << std::endl;
    std::cout << "Total Packets Lost:     " << totalLostPackets << std::endl;

    if (totalTxPackets > 0) 
    {
        double lossRatio = ((double)totalLostPackets / totalTxPackets) * 100.0;
        std::cout << "Packet Loss Ratio:      " << lossRatio << " %" << std::endl;
    }
    std::cout << "======================================" << std::endl;

    Simulator::Destroy ();

    return 0;
}
