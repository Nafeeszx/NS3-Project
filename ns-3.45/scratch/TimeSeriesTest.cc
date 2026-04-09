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

NS_LOG_COMPONENT_DEFINE ("TimeSeriesTest");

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
            std::cout << "Progress: Simulated " << now << " / 30.0 seconds..." << std::endl;
        }
        ticks++;
    }

    Simulator::Schedule (Seconds (samplingInterval), &RecordQueueLength);
}

int main (int argc, char *argv[])
{
    uint32_t nSenders = 2; 
    std::string tcpVariant = "ns3::TcpDctcp"; 
    double gradientGain = 1.0;
    double duration = 30.0; // Run for 30 seconds

    CommandLine cmd;
    cmd.AddValue ("nSenders", "Number of sender nodes", nSenders);
    cmd.AddValue ("tcpVariant", "TCP variant to use", tcpVariant);
    cmd.AddValue ("gradientGain", "The K factor for Gradient DCTCP", gradientGain);
    cmd.Parse (argc, argv);

    std::string safeName = tcpVariant;
    std::replace(safeName.begin(), safeName.end(), ':', '_');
    std::string filename = "timeseries_" + safeName + ".txt";
    queueFile.open(filename);

    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue (tcpVariant));
    if (tcpVariant == "ns3::TcpGradientDctcp")
    {
        Config::SetDefault ("ns3::TcpGradientDctcp::GradientGain", DoubleValue (gradientGain));
    }

    NodeContainer senders, switchNode, receiver;
    senders.Create (nSenders);
    switchNode.Create (1);
    receiver.Create (1);

    InternetStackHelper internet;
    internet.Install (senders);
    internet.Install (switchNode);
    internet.Install (receiver);

    TrafficControlHelper tch;

    // Both protocols use RED Queue for this specific experiment.
    tch.SetRootQueueDisc ("ns3::RedQueueDisc");
    Config::SetDefault ("ns3::RedQueueDisc::MaxSize", StringValue ("4MB"));
    Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));

    if (tcpVariant == "ns3::TcpDctcp" || tcpVariant == "ns3::TcpGradientDctcp") 
    {
        // K=20 packets * 1500 bytes = 30000 bytes
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (30000)); 
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (30000));
    } 
    else 
    {
        // TCP-RED: Min 50 packets (75000 bytes), Max 150 packets (225000 bytes)
        Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (false));
        Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (75000));
        Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (225000));
    }

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
    p2p.SetChannelAttribute ("Delay", StringValue ("50us"));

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

    NetDeviceContainer switchReceiverDevices = p2p.Install (switchNode.Get (0), receiver.Get (0));
    
    // Install the queue and save the pointer so our sampling function can read it
    QueueDiscContainer qdContainer = tch.Install (switchReceiverDevices.Get (0)); 
    bottleneckQueue = qdContainer.Get(0);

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

    BulkSendHelper sourceHelper ("ns3::TcpSocketFactory", sinkAddress);
    ApplicationContainer sourceApps;
    for (uint32_t i = 0; i < nSenders; ++i)
    {
        sourceApps.Add (sourceHelper.Install (senders.Get (i)));
    }

    sourceApps.Start (Seconds (0.1));
    sourceApps.Stop (Seconds (duration));

    std::cout << "Starting Time Series simulation for 30 seconds..." << std::endl;

    // Kick off the first queue measurement at 0.1 seconds
    Simulator::Schedule (Seconds (samplingInterval), &RecordQueueLength);

    Simulator::Stop (Seconds (duration + 1.0));
    Simulator::Run ();

    std::cout << "Simulation complete. Data saved to: " << filename << std::endl;

    queueFile.close();
    Simulator::Destroy ();

    return 0;
}