#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("HybridMobileTopology");

int main (int argc, char *argv[])
{
    // ==========================================
    // 1. COMMAND LINE PARAMETERS
    // ==========================================
    uint32_t nNodes = 20;       // Total wireless nodes
    uint32_t nFlows = 10;       // Number of TCP flows
    uint32_t pps = 100;         // Packets per second
    double speed = 5.0;         // Mobility speed (m/s)
    uint32_t coverageMult = 1;  // Coverage area multiplier
    std::string tcpVariant = "ns3::TcpDctcp"; 

    CommandLine cmd;
    cmd.AddValue ("nNodes", "Number of wireless nodes (20, 40, 60, 80, 100)", nNodes);
    cmd.AddValue ("nFlows", "Number of flows (10, 20, 30, 40, 50)", nFlows);
    cmd.AddValue ("pps", "Packets per second (100, 200, 300, 400, 500)", pps);
    cmd.AddValue ("speed", "Speed of mobile nodes in m/s (5, 10, 15, 20, 25)", speed);
    cmd.AddValue ("coverage", "Coverage area multiplier (1, 2, 3, 4, 5)", coverageMult);
    cmd.AddValue ("tcpVariant", "TCP Variant to use", tcpVariant);
    cmd.Parse (argc, argv);

    // Set the requested TCP variant
    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));

    // ==========================================
    // 2. TOPOLOGY CREATION (THE BONUS)
    // ==========================================
    // Wired chain: Server -> Router -> AP
    NodeContainer wiredNodes; 
    wiredNodes.Create (2); // Node 0: Server, Node 1: Router

    NodeContainer apNode;
    apNode.Create (1);     // Node 2: Wireless Gateway (AP)

    NodeContainer staNodes;
    staNodes.Create (nNodes); // Nodes 3 to N: Mobile Receivers

    // --- Wired Links ---
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("2ms"));

    NetDeviceContainer serverToRouter = p2p.Install (wiredNodes.Get(0), wiredNodes.Get(1));
    NetDeviceContainer routerToAp = p2p.Install (wiredNodes.Get(1), apNode.Get(0));

    // --- Wireless Links (802.11n Infrastructure Mode) ---
    WifiHelper wifi;
    wifi.SetStandard (WIFI_STANDARD_80211n);

    YansWifiPhyHelper wifiPhy;
    YansWifiChannelHelper wifiChannel = YansWifiChannelHelper::Default ();
    wifiPhy.SetChannel (wifiChannel.Create ());

    WifiMacHelper wifiMac;
    Ssid ssid = Ssid ("hybrid-network");

    // AP Configuration
    wifiMac.SetType ("ns3::ApWifiMac", "Ssid", SsidValue (ssid));
    NetDeviceContainer apDevice = wifi.Install (wifiPhy, wifiMac, apNode);

    // STA (Mobile) Configuration
    wifiMac.SetType ("ns3::StaWifiMac", "Ssid", SsidValue (ssid), "ActiveProbing", BooleanValue (false));
    NetDeviceContainer staDevices = wifi.Install (wifiPhy, wifiMac, staNodes);

    // ==========================================
    // 3. MOBILITY & COVERAGE AREA
    // ==========================================
    // Base coverage range is 50 meters. Box size scales with multiplier.
    double baseRange = 50.0;
    double boxSize = baseRange * coverageMult;

    // 1. Explicitly create the Position Allocator using ObjectFactory
    ObjectFactory pos;
    pos.SetTypeId ("ns3::RandomRectanglePositionAllocator");
    pos.Set ("X", StringValue ("ns3::UniformRandomVariable[Min=0.0|Max=" + std::to_string(boxSize) + "]"));
    pos.Set ("Y", StringValue ("ns3::UniformRandomVariable[Min=0.0|Max=" + std::to_string(boxSize) + "]"));
    Ptr<PositionAllocator> taPositionAlloc = pos.Create ()->GetObject<PositionAllocator> ();

    MobilityHelper mobility;

    // 2. Use it for the initial placement of the nodes
    mobility.SetPositionAllocator (taPositionAlloc);

    // 3. Pass the pointer to RandomWaypoint so it knows where it is allowed to walk
    mobility.SetMobilityModel ("ns3::RandomWaypointMobilityModel",
                                "Speed", StringValue ("ns3::ConstantRandomVariable[Constant=" + std::to_string(speed) + "]"),
                                "Pause", StringValue ("ns3::ConstantRandomVariable[Constant=1.0]"),
                                "PositionAllocator", PointerValue (taPositionAlloc));
    mobility.Install (staNodes);

    // Static Nodes (Server, Router, AP): Fixed positions
    MobilityHelper staticMobility;
    staticMobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    staticMobility.Install (wiredNodes);
    staticMobility.Install (apNode);
    // ==========================================
    // 4. INTERNET STACK & ROUTING
    // ==========================================
    InternetStackHelper stack;
    stack.Install (wiredNodes);
    stack.Install (apNode);
    stack.Install (staNodes);

    Ipv4AddressHelper address;

    address.SetBase ("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer serverRouterIf = address.Assign (serverToRouter);

    address.SetBase ("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer routerApIf = address.Assign (routerToAp);

    address.SetBase ("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer apIf = address.Assign (apDevice);
    Ipv4InterfaceContainer staIf = address.Assign (staDevices);

    // Auto-generate routing tables so wired nodes can find the wireless subnets
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // ==========================================
    // 5. TRAFFIC GENERATION (PPS CONTROL)
    // ==========================================
    uint32_t packetSize = 1000; // 1000 bytes per packet
    uint64_t dataRateBps = pps * packetSize * 8; // Calculate bits per second to achieve target PPS

    uint16_t port = 9;

    // Install Sinks (Receivers) on the mobile nodes
    ApplicationContainer sinkApps;
    for (uint32_t i = 0; i < nNodes; ++i)
        {
        PacketSinkHelper sink ("ns3::TcpSocketFactory", InetSocketAddress (Ipv4Address::GetAny (), port));
        sinkApps.Add (sink.Install (staNodes.Get (i)));
        }
    sinkApps.Start (Seconds (0.0));
    sinkApps.Stop (Seconds (20.0));

    // Install Sources (Senders) on the wired Server (Node 0)
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < nFlows; ++i)
        {
        // Distribute flows evenly across available wireless nodes
        Address destAddress (InetSocketAddress (staIf.GetAddress (i % nNodes), port));
        OnOffHelper onoff ("ns3::TcpSocketFactory", destAddress);
        
        // Force continuous flow to strictly follow our DataRate
        onoff.SetAttribute ("OnTime", StringValue ("ns3::ConstantRandomVariable[Constant=1]"));
        onoff.SetAttribute ("OffTime", StringValue ("ns3::ConstantRandomVariable[Constant=0]"));
        onoff.SetAttribute ("DataRate", DataRateValue (DataRate (dataRateBps)));
        onoff.SetAttribute ("PacketSize", UintegerValue (packetSize));

        sourceApps.Add (onoff.Install (wiredNodes.Get (0)));
        }
    sourceApps.Start (Seconds (1.0));
    sourceApps.Stop (Seconds (20.0));

    // ==========================================
    // 6. DATA COLLECTION & RUN
    // ==========================================
    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();

    std::cout << "\nStarting Simulation with:" << std::endl;
    std::cout << "- TCP Variant: " << tcpVariant << std::endl;
    std::cout << "- Nodes: " << nNodes << " | Flows: " << nFlows << std::endl;
    std::cout << "- Speed: " << speed << "m/s | PPS: " << pps << " | Cov Mult: " << coverageMult << "\n" << std::endl;

    Simulator::Stop (Seconds (20.0));
    Simulator::Run ();

    // Extract Stats
    monitor->CheckForLostPackets ();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier> (flowmon.GetClassifier ());
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats ();

    uint32_t totalTx = 0, totalRx = 0, totalLost = 0;
    double totalDelay = 0.0;
    uint64_t totalBytes = 0;

    for (auto const& iter : stats)
        {
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow (iter.first);
        // Only count TCP flows (Protocol 6) to filter out background routing/ARP traffic
        if (t.protocol == 6) 
            {
            totalTx += iter.second.txPackets;
            totalRx += iter.second.rxPackets;
            totalLost += iter.second.lostPackets;
            totalBytes += iter.second.rxBytes;
            if (iter.second.rxPackets > 0)
                {
                totalDelay += iter.second.delaySum.GetSeconds ();
                }
            }
        }

    double throughput = (totalBytes * 8.0) / 19.0 / 1000000.0; // 19s of actual traffic (starts at 1s, ends 20s)
    double avgDelay = totalRx > 0 ? (totalDelay / totalRx) : 0;
    double pdr = totalTx > 0 ? ((double)totalRx / totalTx) * 100.0 : 0;
    double dropRatio = totalTx > 0 ? ((double)totalLost / totalTx) * 100.0 : 0;

    std::cout << "======================================" << std::endl;
    std::cout << "         SIMULATION OUTPUTS           " << std::endl;
    std::cout << "======================================" << std::endl;
    std::cout << "Network Throughput:     " << throughput << " Mbps" << std::endl;
    std::cout << "End-to-end Delay:       " << avgDelay * 1000 << " ms" << std::endl;
    std::cout << "Packet Delivery Ratio:  " << pdr << " %" << std::endl;
    std::cout << "Packet Drop Ratio:      " << dropRatio << " %" << std::endl;
    std::cout << "======================================\n" << std::endl;

    Simulator::Destroy ();
    return 0;
}