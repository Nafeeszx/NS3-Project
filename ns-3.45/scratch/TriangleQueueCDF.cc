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

NS_LOG_COMPONENT_DEFINE ("TriangleQueueCDF");

std::ofstream queueFile;

// Fires every time the queue size changes on our bottleneck link (Router Z -> Host F)
void QueueLengthTracer (uint32_t oldVal, uint32_t newVal)
{
    if (queueFile.is_open())
    {
        queueFile << Simulator::Now ().GetSeconds () << " " << newVal << "\n";
    }
}

int main (int argc, char *argv[])
{
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double gradientGain = 1.0;
    double duration = 4.0;

    CommandLine cmd;
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    // Format output file name safely
    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "triangle_cdf_" + safeName + ".txt";
    queueFile.open(filename);

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    std::cout << "Building Triangle Topology (X-Y-Z) with 6 Hosts..." << std::endl;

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
    if (tcpVariant == "ns3::TcpDctcp" || tcpVariant == "ns3::TcpGradientDctcp") 
    {
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (20)); // K=20
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (20));
        Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("1000p"));
        tch.SetRootQueueDisc ("ns3::RedQueueDisc");
    } 
    else 
    {
        tch.SetRootQueueDisc ("ns3::FifoQueueDisc", "MaxSize", StringValue ("1000p"));
    }

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("10us"));

    Ipv4AddressHelper ipv4;
    uint32_t subnet = 1;
    
    // Helper to auto-assign /24 subnets to every link
    auto AssignIP = [&](NetDeviceContainer ndc) -> Ipv4InterfaceContainer {
        char subnetStr[32];
        snprintf(subnetStr, sizeof(subnetStr), "10.1.%u.0", subnet++);
        ipv4.SetBase(subnetStr, "255.255.255.0");
        return ipv4.Assign(ndc);
    };

    // --- TOPOLOGY WIRING ---
    std::cout << "Wiring Switch Triangle and Host Links..." << std::endl;

    // 1. Core Triangle (X-Y, Y-Z, Z-X)
    AssignIP(p2p.Install(routers.Get(0), routers.Get(1))); // X to Y
    AssignIP(p2p.Install(routers.Get(1), routers.Get(2))); // Y to Z
    AssignIP(p2p.Install(routers.Get(2), routers.Get(0))); // Z to X

    // 2. Hosts A and B to Router X
    AssignIP(p2p.Install(hosts.Get(0), routers.Get(0))); // A to X
    AssignIP(p2p.Install(hosts.Get(1), routers.Get(0))); // B to X

    // 3. Hosts C and D to Router Y
    AssignIP(p2p.Install(hosts.Get(2), routers.Get(1))); // C to Y
    AssignIP(p2p.Install(hosts.Get(3), routers.Get(1))); // D to Y

    // 4. Host E to Router Z
    AssignIP(p2p.Install(hosts.Get(4), routers.Get(2))); // E to Z

    // 5. Host F to Router Z (THE BOTTLENECK LINK)
    NetDeviceContainer linkZF = p2p.Install(routers.Get(2), hosts.Get(5)); 
    QueueDiscContainer qdZF = tch.Install(linkZF);
    Ipv4InterfaceContainer ipZF = AssignIP(linkZF);

    // Attach tracer to Router Z's port facing Host F
    qdZF.Get(0)->TraceConnectWithoutContext("PacketsInQueue", MakeCallback(&QueueLengthTracer));
    Ipv4Address receiverIp = ipZF.GetAddress(1); // IP of Host F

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
    
    for (uint32_t i = 0; i < 5; ++i) { // Hosts 0 to 4
        sourceApps.Add (sourceHelper.Install (hosts.Get (i)));
    }

    sourceApps.Start (Seconds (1.0));
    sourceApps.Stop (Seconds (duration));

    std::cout << "Simulation started: Hosts A,B,C,D,E blasting Host F..." << std::endl;

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    std::cout << "Complete! Queue CDF data saved to " << filename << std::endl;

    queueFile.close();
    Simulator::Destroy ();

    return 0;
}