#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/traffic-control-module.h"
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("ConvergenceTest");

// Global variables to make tracking easy across scheduled events
std::vector<Ptr<PacketSink>> flowSinks;
std::vector<uint64_t> lastTotalRx;
std::ofstream dataFile;
double pollingInterval = 1.0; // Record data every 1 second

// This function calculates Gbps for each flow over the last second
void RecordThroughput ()
{
    if (!dataFile.is_open()) return;

    double now = Simulator::Now ().GetSeconds ();
    dataFile << now;

    for (uint32_t i = 0; i < flowSinks.size (); ++i)
    {
        uint64_t currentRx = flowSinks[i]->GetTotalRx ();
        uint64_t deltaBytes = currentRx - lastTotalRx[i];
        lastTotalRx[i] = currentRx;

        // Convert bytes/sec to Gigabits/sec (Gbps)
        double gbps = (deltaBytes * 8.0) / (pollingInterval * 1e9);
        dataFile << " " << gbps;
    }
    dataFile << "\n";

    // Schedule this function to run again in 1 second
    Simulator::Schedule (Seconds (pollingInterval), &RecordThroughput);
}

int main (int argc, char *argv[])
{
    std::string tcpVariant = "ns3::TcpGradientDctcp"; 
    double gradientGain = 1.0;
    uint32_t k_threshold = 20;

    CommandLine cmd;
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    // Tell ns-3 which TCP version to use globally
    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    // Format output file
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "convergence_" + safeName + ".txt";
    dataFile.open (filename);

    // Nodes: 5 senders + 1 switch + 1 receiver = 7 nodes total
    uint32_t nSenders = 5;
    NodeContainer senders;
    senders.Create (nSenders);
    NodeContainer switchNode;
    switchNode.Create (1);
    NodeContainer receiver;
    receiver.Create (1);

    InternetStackHelper internet;
    internet.Install (senders);
    internet.Install (switchNode);
    internet.Install (receiver);

    // ECN + RED Queue Configuration (K = 20)
    Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
    Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (k_threshold)); 
    Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (k_threshold));
    Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("2000p"));

    // 1 Gbps links as per Figure 16
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("10Mbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("50us")); 

    TrafficControlHelper tch;
    tch.SetRootQueueDisc ("ns3::RedQueueDisc");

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

    // Bottleneck Link
    NetDeviceContainer switchReceiverDevices = p2p.Install (switchNode.Get (0), receiver.Get (0));
    tch.Install (switchReceiverDevices.Get (0)); // Queue on bottleneck

    ipv4.SetBase ("10.2.1.0", "255.255.255.0");
    Ipv4InterfaceContainer receiverInterfaces = ipv4.Assign (switchReceiverDevices);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    Ipv4Address receiverIp = receiverInterfaces.GetAddress (1);
    
    // Arrays for scheduling staggered starts
    double startTimes[5] = {0.0, 30.0, 60.0, 90.0, 120.0};
    double stopTimes[5]  = {300.0, 240.0, 210.0, 180.0, 150.0};

    for (uint32_t i = 0; i < nSenders; ++i)
    {
        uint16_t port = 50001 + i; // Different port for each flow

        // Setup Receiver Sink
        Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
        PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
        ApplicationContainer sinkApp = sinkHelper.Install (receiver.Get (0));
        sinkApp.Start (Seconds (0.0));
        sinkApp.Stop (Seconds (300.0));
        
        // Save the sink pointer to our global list so we can poll it
        flowSinks.push_back (DynamicCast<PacketSink> (sinkApp.Get (0)));
        lastTotalRx.push_back (0);

        // Setup Sender Source
        Address sinkAddress (InetSocketAddress (receiverIp, port));
        BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
        ApplicationContainer sourceApp = sourceHelper.Install (senders.Get (i));
        
        sourceApp.Start (Seconds (startTimes[i]));
        sourceApp.Stop (Seconds (stopTimes[i]));
    }

    std::cout << "Running Convergence Test for 300 seconds..." << std::endl;

    // Start logging data at exactly 1.0 seconds
    Simulator::Schedule (Seconds (pollingInterval), &RecordThroughput);

    Simulator::Stop (Seconds (300.0));
    Simulator::Run ();

    dataFile.close ();
    Simulator::Destroy ();
    
    std::cout << "Simulation complete. Data saved to " << filename << std::endl;

    return 0;
}