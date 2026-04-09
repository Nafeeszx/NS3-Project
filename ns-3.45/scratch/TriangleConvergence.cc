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

NS_LOG_COMPONENT_DEFINE ("TriangleConvergence");

std::vector<Ptr<PacketSink>> flowSinks;
std::vector<uint64_t> lastTotalRx;
std::ofstream dataFile;
double pollingInterval = 1.0; 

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

        double gbps = (deltaBytes * 8.0) / (pollingInterval * 1e9);
        dataFile << " " << gbps;
    }
    dataFile << std::endl;

    Simulator::Schedule (Seconds (pollingInterval), &RecordThroughput);
}

int main (int argc, char *argv[])
{
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double gradientGain = 1.0;
    double duration = 270.0; 

    CommandLine cmd;
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "triangle_convergence_" + safeName + ".txt";
    dataFile.open (filename);

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    
    // Explicitly set TCP Segment Size to 1440 for faster simulation processing
    Config::SetDefault ("ns3::TcpSocket::SegmentSize", UintegerValue (1440));

    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    NodeContainer routers; routers.Create (3); // X=0, Y=1, Z=2
    NodeContainer hosts; hosts.Create (6);     // A=0, B=1, C=2, D=3, E=4, F=5

    InternetStackHelper internet;
    internet.Install (routers);
    internet.Install (hosts);

    TrafficControlHelper tch;
    tch.SetRootQueueDisc ("ns3::RedQueueDisc");
    Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("4MB"));
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));

    if (tcpVariant == "ns3::TcpDctcp" || tcpVariant == "ns3::TcpGradientDctcp") 
    {
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (30000)); 
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (30000));
    } 
    else 
    {
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (false));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (75000));
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (225000));
    }

    // --- FIX: 10Gbps CORE LINKS (Prevents unintended packet loss at X and Y) ---
    PointToPointHelper p2pCore;
    p2pCore.SetDeviceAttribute ("DataRate", StringValue ("10Gbps"));
    p2pCore.SetChannelAttribute ("Delay", StringValue ("10us"));

    // --- 1Gbps EDGE LINKS ---
    PointToPointHelper p2pEdge;
    p2pEdge.SetDeviceAttribute ("DataRate", StringValue ("10Mbps"));
    p2pEdge.SetChannelAttribute ("Delay", StringValue ("10us"));

    Ipv4AddressHelper ipv4;
    uint32_t subnet = 1;
    auto AssignIP = [&](NetDeviceContainer ndc) -> Ipv4InterfaceContainer {
        char subnetStr[32];
        snprintf(subnetStr, sizeof(subnetStr), "10.1.%u.0", subnet++);
        ipv4.SetBase(subnetStr, "255.255.255.0");
        return ipv4.Assign(ndc);
    };

    // Wiring 10Gbps Core
    AssignIP(p2pCore.Install(routers.Get(0), routers.Get(1))); // X-Y
    AssignIP(p2pCore.Install(routers.Get(1), routers.Get(2))); // Y-Z
    AssignIP(p2pCore.Install(routers.Get(2), routers.Get(0))); // Z-X

    // Wiring 1Gbps Edge
    AssignIP(p2pEdge.Install(hosts.Get(0), routers.Get(0))); // A -> X
    AssignIP(p2pEdge.Install(hosts.Get(1), routers.Get(0))); // B -> X
    AssignIP(p2pEdge.Install(hosts.Get(2), routers.Get(1))); // C -> Y
    AssignIP(p2pEdge.Install(hosts.Get(3), routers.Get(1))); // D -> Y
    AssignIP(p2pEdge.Install(hosts.Get(4), routers.Get(2))); // E -> Z

    // Bottleneck Link: Router Z to Host F
    NetDeviceContainer linkZF = p2pEdge.Install(routers.Get(2), hosts.Get(5)); 
    tch.Install(linkZF); // ONLY install the 4MB RED queue at the actual bottleneck
    Ipv4InterfaceContainer ipZF = AssignIP(linkZF);
    Ipv4Address receiverIp = ipZF.GetAddress(1);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    double startTimes[5] = {0.0, 30.0, 60.0, 90.0, 120.0};
    double stopTimes[5]  = {270.0, 240.0, 210.0, 180.0, 150.0};

    for (uint32_t i = 0; i < 5; ++i) 
    {
        uint16_t port = 50001 + i; 
        Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
        PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
        ApplicationContainer sinkApp = sinkHelper.Install (hosts.Get(5));
        sinkApp.Start (Seconds (0.0));
        sinkApp.Stop (Seconds (duration));
        
        flowSinks.push_back (DynamicCast<PacketSink> (sinkApp.Get (0)));
        lastTotalRx.push_back (0);

        Address sinkAddress (InetSocketAddress (receiverIp, port));
        BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
        ApplicationContainer sourceApp = sourceHelper.Install (hosts.Get(i));
        
        sourceApp.Start (Seconds (startTimes[i]));
        sourceApp.Stop (Seconds (stopTimes[i]));
    }

    std::cout << "Starting FAST Convergence Test..." << std::endl;

    Simulator::Schedule (Seconds (pollingInterval), &RecordThroughput);

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    dataFile.close ();
    Simulator::Destroy ();
    
    std::cout << "Done! Data saved to " << filename << std::endl;

    return 0;
}