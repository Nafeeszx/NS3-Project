#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/traffic-control-module.h"
#include <fstream>
#include <string>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("IncastQueryDelay");

// Global variables to track completion time
double lastRxTime = 0.0;
uint64_t totalBytesReceived = 0;

// This function fires every time the receiver gets a packet
void RxTrace (Ptr<const Packet> p, const Address &addr)
{
    lastRxTime = Simulator::Now ().GetSeconds ();
    totalBytesReceived += p->GetSize ();
}

int main (int argc, char *argv[])
{
    uint32_t nServers = 10; 
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double rtoMs = 10.0; // TCP Minimum RTO in milliseconds (10ms or 300ms in paper)
    
    CommandLine cmd;
    cmd.AddValue ("nServers", "Number of server nodes", nServers);
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("rtoMs", "Minimum RTO in ms", rtoMs);
    cmd.Parse (argc, argv);

    // Format output file
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "incast_delay_" + safeName + "_RTO" + std::to_string((int)rtoMs) + ".txt";

    // Set TCP Variant
    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    
    // Set the Minimum RTO (Crucial for this specific experiment!)
    Config::SetDefault ("ns3::TcpSocketBase::MinRto", TimeValue (MilliSeconds (rtoMs)));

    // Create Nodes: n servers, 1 switch, 1 client (receiver)
    NodeContainer servers, switchNode, client;
    servers.Create (nServers);
    switchNode.Create (1);
    client.Create (1);

    InternetStackHelper internet;
    internet.Install (servers);
    internet.Install (switchNode);
    internet.Install (client);

    TrafficControlHelper tch;

    // As per the paper: Static allocation of exactly 100 packets.
    if (tcpVariant == "ns3::TcpDctcp" || tcpVariant == "ns3::TcpGradientDctcp") 
    {
        // DCTCP needs ECN enabled, K=20 threshold, total size 100 packets
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
        Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (20)); 
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (20));
        Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("100p"));
        tch.SetRootQueueDisc ("ns3::RedQueueDisc");
    } 
    else 
    {
        // Standard TCP operates with a simple 100-packet Drop-Tail queue
        tch.SetRootQueueDisc ("ns3::FifoQueueDisc", "MaxSize", StringValue ("100p"));
    }

    // 1Gbps links 
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("25us")); // Low datacenter delay

    Ipv4AddressHelper ipv4;
    std::vector<NetDeviceContainer> serverSwitchDevices(nServers);
    for (uint32_t i = 0; i < nServers; ++i)
    {
        serverSwitchDevices[i] = p2p.Install (servers.Get (i), switchNode.Get (0));
        std::ostringstream subnet;
        subnet << "10.1." << i + 1 << ".0";
        ipv4.SetBase (subnet.str ().c_str (), "255.255.255.0");
        ipv4.Assign (serverSwitchDevices[i]);
    }

    // Bottleneck Link (Switch to Client)
    NetDeviceContainer switchClientDevices = p2p.Install (switchNode.Get (0), client.Get (0));
    tch.Install (switchClientDevices.Get (0)); // 100-packet queue installed here

    ipv4.SetBase ("10.2.1.0", "255.255.255.0");
    Ipv4InterfaceContainer clientInterfaces = ipv4.Assign (switchClientDevices);
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    uint16_t port = 50000;
    Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
    PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
    ApplicationContainer sinkApp = sinkHelper.Install (client.Get (0));
    
    // Hook up our trace to record packet arrival times
    sinkApp.Get(0)->TraceConnectWithoutContext("Rx", MakeCallback(&RxTrace));

    sinkApp.Start (Seconds (0.0)); 
    sinkApp.Stop (Seconds (10.0)); // Timeout safety net
    
    Ipv4Address clientIp = clientInterfaces.GetAddress (1);
    Address sinkAddress (InetSocketAddress (clientIp, port));

    // INCAST MATH: Total query size is 1MB (1,000,000 bytes)
    // Each server sends exactly (1,000,000 / n) bytes
    uint32_t bytesPerServer = 1000000 / nServers;
    double startTime = 1.0;

    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    sourceHelper.SetAttribute ("MaxBytes", UintegerValue (bytesPerServer));
    
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < nServers; ++i)
    {
        sourceApps.Add (sourceHelper.Install (servers.Get (i)));
    }

    // Fire all servers at the EXACT same microsecond
    sourceApps.Start (Seconds (startTime));
    sourceApps.Stop (Seconds (10.0));

    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // Calculate Completion Time (Delay)
    // Formula: Time of the very last packet received - Start Time
    double completionTimeSec = lastRxTime - startTime;
    double completionTimeMs = completionTimeSec * 1000.0;

    std::cout << "Servers: " << nServers << " | TCP: " << tcpVariant << " | RTO: " << rtoMs << "ms" << std::endl;
    std::cout << "Target Data: 1.0 MB | Received: " << totalBytesReceived / 1000000.0 << " MB" << std::endl;
    std::cout << "Query Delay: " << completionTimeMs << " ms" << std::endl;

    // Append to file
    std::ofstream outFile;
    outFile.open(filename, std::ios_base::app);
    if (outFile.is_open()) {
        outFile << nServers << " " << completionTimeMs << "\n";
        outFile.close();
    }

    Simulator::Destroy ();
    return 0;
}