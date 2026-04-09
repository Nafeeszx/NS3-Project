#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/traffic-control-module.h"
#include <fstream>
#include <string>
#include <algorithm>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("TriangleTimeSeries");

std::ofstream queueFile;
Ptr<QueueDisc> bottleneckQueue;
double samplingInterval = 0.1; // Sample every 10 milliseconds

// This function runs every 10ms to snapshot the queue size
void RecordQueueLength ()
{
    if (queueFile.is_open() && bottleneckQueue)
    {
        double now = Simulator::Now ().GetSeconds ();
        
        // Ask for exact bytes instead of estimating by packets
        uint32_t bytes = bottleneckQueue->GetNBytes ();
        double kb = bytes / 1000.0; // Convert to KB for the graph
        
        queueFile << now << " " << kb << std::endl; // Flush to disk instantly
        
        static int ticks = 0;
        if (ticks % 100 == 0 && ticks > 0) {
            std::cout << "Progress: Simulated " << now << " / 30.0 seconds..." << std::endl;
        }
        ticks++;
    }

    Simulator::Schedule (Seconds (samplingInterval), &RecordQueueLength);
}

int main (int argc, char *argv[])
{
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double gradientGain = 1.0;
    double duration = 30.0; // Run for 30 seconds

    CommandLine cmd;
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    // Format output file name safely
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "triangle_timeseries_" + safeName + ".txt";
    queueFile.open(filename);

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    std::cout << "Building Triangle Topology (X-Y-Z) for 30-sec Time-Series Test..." << std::endl;

    // --- NODE CREATION ---
    NodeContainer routers; 
    routers.Create (3); // 0: X, 1: Y, 2: Z

    NodeContainer hosts;
    hosts.Create (6); // 0: A, 1: B, 2: C, 3: D, 4: E, 5: F

    InternetStackHelper internet;
    internet.Install (routers);
    internet.Install (hosts);

    // --- QUEUE CONFIGURATION ---
    TrafficControlHelper tch;
    tch.SetRootQueueDisc ("ns3::RedQueueDisc");
    Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("4MB")); // 4MB Buffer
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));

    if (tcpVariant == "ns3::TcpDctcp" || tcpVariant == "ns3::TcpGradientDctcp") 
    {
        // DCTCP Settings: Step-marking ECN with K=20 (30,000 bytes)
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (30000)); 
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (30000));
    } 
    else 
    {
        // TCP-RED Settings: No ECN, gentle probabilistic dropping to manage queue
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (false));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (75000));
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (225000));
    }

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("10us"));

    Ipv4AddressHelper ipv4;
    uint32_t subnet = 1;
    
    // Auto-assign subnets
    auto AssignIP = [&](NetDeviceContainer ndc) -> Ipv4InterfaceContainer {
        char subnetStr[32];
        snprintf(subnetStr, sizeof(subnetStr), "10.1.%u.0", subnet++);
        ipv4.SetBase(subnetStr, "255.255.255.0");
        return ipv4.Assign(ndc);
    };

    // --- TOPOLOGY WIRING ---
    // 1. Core Triangle (X-Y, Y-Z, Z-X)
    AssignIP(p2p.Install(routers.Get(0), routers.Get(1))); 
    AssignIP(p2p.Install(routers.Get(1), routers.Get(2))); 
    AssignIP(p2p.Install(routers.Get(2), routers.Get(0))); 

    // 2. Hosts A and B to Router X
    AssignIP(p2p.Install(hosts.Get(0), routers.Get(0))); 
    AssignIP(p2p.Install(hosts.Get(1), routers.Get(0))); 

    // 3. Hosts C and D to Router Y
    AssignIP(p2p.Install(hosts.Get(2), routers.Get(1))); 
    AssignIP(p2p.Install(hosts.Get(3), routers.Get(1))); 

    // 4. Host E to Router Z
    AssignIP(p2p.Install(hosts.Get(4), routers.Get(2))); 

    // 5. Host F to Router Z (THE BOTTLENECK LINK)
    NetDeviceContainer linkZF = p2p.Install(routers.Get(2), hosts.Get(5)); 
    QueueDiscContainer qdZF = tch.Install(linkZF);
    Ipv4InterfaceContainer ipZF = AssignIP(linkZF);

    // Save bottleneck queue pointer for the sampling function
    bottleneckQueue = qdZF.Get(0);
    Ipv4Address receiverIp = ipZF.GetAddress(1);

    std::cout << "Populating Global Routing Tables..." << std::endl;
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // --- APPLICATION SETUP ---
    uint16_t port = 50000;
    
    // Receiver App on Host F
    Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
    PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
    ApplicationContainer sinkApp = sinkHelper.Install (hosts.Get(5));
    sinkApp.Start (Seconds (0.0)); 
    sinkApp.Stop (Seconds (duration + 1.0));

    // Sender Apps (Hosts A, B, C, D, E sending to F)
    Address sinkAddress (InetSocketAddress (receiverIp, port));
    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    ApplicationContainer sourceApps;
    
    for (uint32_t i = 0; i < 5; ++i) { 
        sourceApps.Add (sourceHelper.Install (hosts.Get (i)));
    }

    sourceApps.Start (Seconds (1.0));
    sourceApps.Stop (Seconds (duration));

    // Kick off the first queue measurement at 0.1 seconds
    Simulator::Schedule (Seconds (samplingInterval), &RecordQueueLength);

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    std::cout << "Complete! Data saved to: " << filename << std::endl;

    queueFile.close();
    Simulator::Destroy ();

    return 0;
}