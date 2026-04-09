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

NS_LOG_COMPONENT_DEFINE ("FatTreeTimeSeries");

std::ofstream queueFile;
Ptr<QueueDisc> bottleneckQueue;
double samplingInterval = 0.1; // Sample every 0.1 seconds

void RecordQueueLength ()
{
    if (queueFile.is_open() && bottleneckQueue)
    {
        double now = Simulator::Now ().GetSeconds ();
        
        // Ask for exact bytes instead of estimating by packets
        uint32_t bytes = bottleneckQueue->GetNBytes ();
        double kb = bytes / 1000.0; // Convert to KB for the graph
        
        queueFile << now << " " << kb << std::endl;
        
        static int ticks = 0;
        if (ticks % 100 == 0 && ticks > 0) {
            std::cout << "Progress: Simulated " << now << " seconds..." << std::endl;
        }
        ticks++;
    }

    Simulator::Schedule (Seconds (samplingInterval), &RecordQueueLength);
}

int main (int argc, char *argv[])
{
    uint32_t nSenders = 20; 
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double gradientGain = 1.0;
    double duration = 30.0;

    CommandLine cmd;
    cmd.AddValue ("nSenders", "Number of sender nodes (Max 53)", nSenders);
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    // Limit senders to max available (54 total servers - 1 receiver = 53)
    if (nSenders > 53) nSenders = 53;

    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "fattree_timeseries_" + safeName + ".txt";
    queueFile.open(filename);

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    // --- FAT TREE PARAMETERS (k=6) ---
    uint32_t k = 6;
    uint32_t num_pods = k;
    uint32_t num_core = (k/2) * (k/2); // 9
    uint32_t agg_per_pod = k/2;        // 3
    uint32_t edge_per_pod = k/2;       // 3
    uint32_t servers_per_edge = k/2;   // 3

    std::cout << "Building 6-ary Fat Tree Topology..." << std::endl;
    std::cout << "- Core Switches: " << num_core << std::endl;
    std::cout << "- Pods: " << num_pods << " (Total Agg: 18, Total Edge: 18)" << std::endl;
    std::cout << "- Servers: 54" << std::endl;

    // --- NODE CREATION ---
    NodeContainer coreNodes; 
    coreNodes.Create (num_core);
    
    std::vector<NodeContainer> aggNodes(num_pods);
    std::vector<NodeContainer> edgeNodes(num_pods);
    std::vector<std::vector<NodeContainer>> serverNodes(num_pods, std::vector<NodeContainer>(edge_per_pod));

    for (uint32_t p = 0; p < num_pods; ++p) {
        aggNodes[p].Create (agg_per_pod);
        edgeNodes[p].Create (edge_per_pod);
        for (uint32_t e = 0; e < edge_per_pod; ++e) {
            serverNodes[p][e].Create (servers_per_edge);
        }
    }

    InternetStackHelper internet;
    internet.InstallAll ();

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
    
    // Lambda function to automatically assign unique /24 subnets to every link
    auto AssignIP = [&](NetDeviceContainer ndc) -> Ipv4InterfaceContainer {
        char subnetStr[32];
        snprintf(subnetStr, sizeof(subnetStr), "10.1.%u.0", subnet++);
        ipv4.SetBase(subnetStr, "255.255.255.0");
        return ipv4.Assign(ndc);
    };

    // --- TOPOLOGY WIRING ---
    std::cout << "Wiring 162 links..." << std::endl;

    // 1. Core to Aggregation
    for (uint32_t p = 0; p < num_pods; ++p) {
        for (uint32_t a = 0; a < agg_per_pod; ++a) {
            for (uint32_t c = 0; c < k/2; ++c) {
                uint32_t core_idx = a * (k/2) + c;
                NetDeviceContainer ndc = p2p.Install (aggNodes[p].Get(a), coreNodes.Get(core_idx));
                tch.Install(ndc);
                AssignIP(ndc);
            }
        }
    }

    // 2. Aggregation to Edge (Full Mesh inside each pod)
    for (uint32_t p = 0; p < num_pods; ++p) {
        for (uint32_t a = 0; a < agg_per_pod; ++a) {
            for (uint32_t e = 0; e < edge_per_pod; ++e) {
                NetDeviceContainer ndc = p2p.Install (aggNodes[p].Get(a), edgeNodes[p].Get(e));
                tch.Install(ndc);
                AssignIP(ndc);
            }
        }
    }

    // 3. Edge to Servers
    QueueDiscContainer bottleneckQd;
    Ipv4Address receiverIp;

    for (uint32_t p = 0; p < num_pods; ++p) {
        for (uint32_t e = 0; e < edge_per_pod; ++e) {
            for (uint32_t s = 0; s < servers_per_edge; ++s) {
                NetDeviceContainer ndc = p2p.Install (edgeNodes[p].Get(e), serverNodes[p][e].Get(s));
                
                // Install queues
                QueueDiscContainer qd = tch.Install(ndc);
                Ipv4InterfaceContainer ifaces = AssignIP(ndc);

                // Designate Pod 0, Edge 0, Server 0 as the Receiver
                if (p == 0 && e == 0 && s == 0) {
                    receiverIp = ifaces.GetAddress(1);
                    // ndc.Get(0) is the switch port. Save it for time series measurement!
                    bottleneckQueue = qd.Get(0);
                }
            }
        }
    }

    std::cout << "Populating Global Routing Tables (This takes a moment)..." << std::endl;
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // --- APPLICATION SETUP ---
    uint16_t port = 50000;
    
    // Receiver App
    Ptr<Node> receiverNode = serverNodes[0][0].Get(0);
    Address sinkLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
    PacketSinkHelper sinkHelper ("ns3::TcpSocketFactory", sinkLocalAddress);
    ApplicationContainer sinkApp = sinkHelper.Install (receiverNode);
    sinkApp.Start (Seconds (0.0)); 
    sinkApp.Stop (Seconds (duration + 1.0));

    // Sender Apps (Select random servers across the topology)
    Address sinkAddress (InetSocketAddress (receiverIp, port));
    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    ApplicationContainer sourceApps;
    
    uint32_t sendersAdded = 0;
    for (uint32_t p = 0; p < num_pods && sendersAdded < nSenders; ++p) {
        for (uint32_t e = 0; e < edge_per_pod && sendersAdded < nSenders; ++e) {
            for (uint32_t s = 0; s < servers_per_edge && sendersAdded < nSenders; ++s) {
                if (p == 0 && e == 0 && s == 0) continue; // Skip receiver
                
                sourceApps.Add (sourceHelper.Install (serverNodes[p][e].Get(s)));
                sendersAdded++;
            }
        }
    }

    sourceApps.Start (Seconds (1.0));
    sourceApps.Stop (Seconds (duration));

    std::cout << "Simulation started with " << nSenders << " senders blasting the receiver..." << std::endl;

    // Kick off the first queue measurement at 0.1 seconds
    Simulator::Schedule (Seconds (samplingInterval), &RecordQueueLength);

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    std::cout << "Complete! Data saved to " << filename << std::endl;

    queueFile.close();
    Simulator::Destroy ();

    return 0;
}