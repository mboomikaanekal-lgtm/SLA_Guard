
#include "SlaGuardController.h"

#include <string>
#include <algorithm>

#include "inet/common/packet/Packet.h"
#include "inet/networklayer/common/DscpTag_m.h"
#include "inet/transportlayer/common/L4PortTag_m.h"

Define_Module(SlaGuardController);

void SlaGuardController::initialize()
{
    monitoringInterval = par("monitoringInterval");
    trafficEngineeringThreshold =
        par("trafficEngineeringThreshold").doubleValue();

    bestEffortLimit =
        par("bestEffortLimit").doubleValue();

    adaptiveBestEffortRate =
        par("adaptiveBestEffortRate").doubleValue();

    linkCapacity =
        par("linkCapacity").doubleValue();

    trafficStartTime =
        par("trafficStartTime").doubleValue();

    trafficStopTime =
        par("trafficStopTime").doubleValue();

    if (monitoringInterval <= SIMTIME_ZERO)
        throw cRuntimeError("Invalid monitoring interval");

    if (trafficStopTime <= trafficStartTime)
        throw cRuntimeError("Invalid traffic measurement period");

    if (bestEffortLimit <= 0 || linkCapacity <= 0)
        throw cRuntimeError("Invalid bandwidth configuration");

    const char *hostNames[3] = {
        "host8", "host7", "host6"
    };

    const char *classNames[3] = {
        "GOLD", "SILVER", "BESTEFFORT"
    };

    for (int i = 0; i < 3; i++) {
        cModule *host =
            getParentModule()->getSubmodule(hostNames[i]);

        if (host == nullptr)
            throw cRuntimeError("%s not found", hostNames[i]);

        receiverApps[i] = host->getSubmodule("app", 0);

        if (receiverApps[i] == nullptr)
            throw cRuntimeError(
                "Receiver application missing on %s",
                hostNames[i]);

        receiverApps[i]->subscribe("packetReceived", this);

        EV_INFO << "Monitoring " << classNames[i]
                << " on " << hostNames[i] << "\n";
    }

    // Initialize all configured Best Effort queue servers.
    currentBestEffortRate = bestEffortLimit;
    applyBestEffortRate(currentBestEffortRate);

    lastMonitorTime = simTime();

    monitorTimer = new cMessage("slaMonitorTimer");
    scheduleAt(simTime() + monitoringInterval, monitorTimer);

    EV_INFO << "\n====================================\n";
    EV_INFO << "SLA-GUARD CONTROLLER INITIALIZED\n";
    EV_INFO << "Gold minimum: " << goldMinimum << " Mbps\n";
    EV_INFO << "Silver minimum: " << silverMinimum << " Mbps\n";
    EV_INFO << "Best Effort maximum: "
            << bestEffortLimit / 1e6 << " Mbps\n";
    EV_INFO << "Adaptive Best Effort rate: "
            << adaptiveBestEffortRate / 1e6 << " Mbps\n";
    EV_INFO << "Traffic period: "
            << trafficStartTime << "s to "
            << trafficStopTime << "s\n";
    EV_INFO << "====================================\n";
}

void SlaGuardController::applyBestEffortRate(double rateBps)
{
    const char *leafNames[2] = {"leaf1", "leaf2"};

    int updatedQueues = 0;

    for (int l = 0; l < 2; l++) {
        cModule *leaf =
            getParentModule()->getSubmodule(leafNames[l]);

        if (leaf == nullptr)
            continue;

        int interfaceCount =
            leaf->getSubmoduleVectorSize("eth");

        for (int i = 0; i < interfaceCount; i++) {
            cModule *eth =
                leaf->getSubmodule("eth", i);

            if (eth == nullptr)
                continue;

            cModule *queue =
                eth->getSubmodule("queue");

            if (queue == nullptr)
                continue;

            cModule *server =
                queue->getSubmodule("bestEffortServer");

            if (server == nullptr)
                continue;

            if (!server->hasPar("processingBitrate"))
                continue;

            cPar& bitrate =
                server->par("processingBitrate");

            bitrate.setDoubleValue(rateBps);
            updatedQueues++;
        }
    }

    if (updatedQueues == 0) {
        EV_WARN << "No Best Effort queue servers found "
                << "for adaptive rate update\n";
    }
    else {
        EV_INFO << "[TRAFFIC ENGINEERING] Updated "
                << updatedQueues << " queue servers to "
                << rateBps / 1e6 << " Mbps\n";
    }
}

void SlaGuardController::performTrafficEngineering(
    double aggregateMbps)
{
    double thresholdMbps =
        (linkCapacity * trafficEngineeringThreshold) / 1e6;

    double newRate = bestEffortLimit;

    if (aggregateMbps > thresholdMbps)
        newRate = adaptiveBestEffortRate;

    if (newRate != currentBestEffortRate) {
        EV_WARN << "[TRAFFIC ENGINEERING] Aggregate throughput "
                << aggregateMbps << " Mbps exceeds/clears "
                << thresholdMbps << " Mbps threshold\n";

        currentBestEffortRate = newRate;
        applyBestEffortRate(currentBestEffortRate);
        trafficEngineeringActions++;
    }
}

void SlaGuardController::resetIntervalCounters()
{
    for (int i = 0; i < 3; i++) {
        intervalBytes[i] = 0;
        intervalPackets[i] = 0;
    }
}

void SlaGuardController::handleMessage(cMessage *msg)
{
    if (msg != monitorTimer)
        throw cRuntimeError("Unexpected message received");

    const char *names[3] = {
        "GOLD", "SILVER", "BESTEFFORT"
    };

    simtime_t now = simTime();

    double elapsed =
        (now - lastMonitorTime).dbl();

    if (elapsed <= 0)
        throw cRuntimeError("Invalid elapsed monitoring time");

    // Only count the part of this interval during which
    // traffic was configured to run.
    double activeStart =
        std::max(lastMonitorTime.dbl(), trafficStartTime);

    double activeStop =
        std::min(now.dbl(), trafficStopTime);

    double activeSeconds =
        std::max(0.0, activeStop - activeStart);

    EV_INFO << "\n========== PERIODIC SLA MONITOR ==========\n";
    EV_INFO << "Simulation time: " << now << "\n";

    double intervalThroughput[3] = {0, 0, 0};
    double aggregateMbps = 0;

    if (activeSeconds > 0) {
        for (int i = 0; i < 3; i++) {
            intervalThroughput[i] =
                intervalBytes[i] * 8.0 /
                activeSeconds / 1e6;

            aggregateMbps += intervalThroughput[i];

            EV_INFO << names[i]
                    << " | Packets: " << intervalPackets[i]
                    << " | Bytes: " << intervalBytes[i]
                    << " | Throughput: "
                    << intervalThroughput[i]
                    << " Mbps\n";

            if (i == 0 &&
                intervalThroughput[i] < goldMinimum) {
                slaViolations[i]++;
                EV_WARN << "[GOLD SLA VIOLATION] Required "
                        << goldMinimum << " Mbps\n";
            }

            if (i == 1 &&
                intervalThroughput[i] < silverMinimum) {
                slaViolations[i]++;
                EV_WARN << "[SILVER SLA VIOLATION] Required "
                        << silverMinimum << " Mbps\n";
            }

            if (i == 2 &&
                intervalThroughput[i] >
                bestEffortLimit / 1e6) {
                slaViolations[i]++;
                EV_WARN << "[BEST EFFORT LIMIT EXCEEDED]\n";
            }
        }

        // Adaptive bandwidth allocation based on measured
        // aggregate receiver throughput.
        performTrafficEngineering(aggregateMbps);
    }
    else {
        EV_INFO << "Traffic measurement period not active\n";
    }

    EV_INFO << "Aggregate throughput: "
            << aggregateMbps << " Mbps\n";

    EV_INFO << "Current Best Effort shaping rate: "
            << currentBestEffortRate / 1e6 << " Mbps\n";

    EV_INFO << "==========================================\n";

    resetIntervalCounters();
    lastMonitorTime = now;

    scheduleAt(simTime() + monitoringInterval, monitorTimer);
}

void SlaGuardController::receiveSignal(
    cComponent *source,
    simsignal_t signalID,
    cObject *obj,
    cObject *details)
{
    (void)source;
    (void)signalID;
    (void)details;

    inet::Packet *packet =
        dynamic_cast<inet::Packet *>(obj);

    if (packet == nullptr)
        return;

    long long packetBytes =
        packet->getByteLength();

    auto portTag =
        packet->findTag<inet::L4PortInd>();

    auto dscpTag =
        packet->findTag<inet::DscpInd>();

    if (portTag == nullptr || dscpTag == nullptr) {
        unknownPackets++;
        unknownBytes += packetBytes;
        return;
    }

    int destinationPort =
        portTag->getDestPort();

    int dscp =
        dscpTag->getDifferentiatedServicesCodePoint();

    int trafficClass = -1;

    if (destinationPort == 5000 && dscp == 46)
        trafficClass = 0;
    else if (destinationPort == 5001 && dscp == 26)
        trafficClass = 1;
    else if (destinationPort == 5002 && dscp == 0)
        trafficClass = 2;

    if (trafficClass == -1) {
        unknownPackets++;
        unknownBytes += packetBytes;

        if (destinationPort == 5000 ||
            destinationPort == 5001 ||
            destinationPort == 5002) {
            mismatchedPackets++;
        }

        EV_WARN << "[UNKNOWN OR MISMATCHED PACKET]"
                << " Port: " << destinationPort
                << " DSCP: " << dscp << "\n";

        return;
    }

    // Count only packets received inside the configured
    // traffic measurement window.
    if (simTime().dbl() < trafficStartTime ||
        simTime().dbl() >= trafficStopTime)
        return;

    receivedPackets[trafficClass]++;
    receivedBytes[trafficClass] += packetBytes;

    intervalPackets[trafficClass]++;
    intervalBytes[trafficClass] += packetBytes;
}

void SlaGuardController::finish()
{
    if (monitorTimer != nullptr) {
        cancelAndDelete(monitorTimer);
        monitorTimer = nullptr;
    }

    for (int i = 0; i < 3; i++) {
        if (receiverApps[i] != nullptr)
            receiverApps[i]->unsubscribe(
                "packetReceived", this);
    }

    double measuredEnd =
        std::min(simTime().dbl(), trafficStopTime);

    double duration =
        std::max(0.0, measuredEnd - trafficStartTime);

    double throughput[3] = {0, 0, 0};

    if (duration > 0) {
        for (int i = 0; i < 3; i++) {
            throughput[i] =
                receivedBytes[i] * 8.0 /
                duration / 1e6;
        }
    }

    const char *names[3] = {
        "GOLD", "SILVER", "BESTEFFORT"
    };

    EV_INFO << "\n";
    EV_INFO << "============================================\n";
    EV_INFO << "         SLA-GUARD FINAL RESULTS\n";
    EV_INFO << "============================================\n";

    for (int i = 0; i < 3; i++) {
        EV_INFO << "\n" << names[i] << "\n";
        EV_INFO << "Received packets: "
                << receivedPackets[i] << "\n";
        EV_INFO << "Received bytes: "
                << receivedBytes[i] << "\n";
        EV_INFO << "Average throughput: "
                << throughput[i] << " Mbps\n";
        EV_INFO << "SLA violations: "
                << slaViolations[i] << "\n";
    }

    EV_INFO << "\nGOLD SLA: "
            << (throughput[0] >= goldMinimum
                ? "MET" : "VIOLATED") << "\n";

    EV_INFO << "SILVER SLA: "
            << (throughput[1] >= silverMinimum
                ? "MET" : "VIOLATED") << "\n";

    EV_INFO << "BEST EFFORT LIMIT: "
            << (throughput[2] <= bestEffortLimit / 1e6
                ? "WITHIN LIMIT" : "EXCEEDED") << "\n";

    EV_INFO << "\nUnknown packets: "
            << unknownPackets << "\n";

    EV_INFO << "Unknown bytes: "
            << unknownBytes << "\n";

    EV_INFO << "Mismatched packets: "
            << mismatchedPackets << "\n";

    EV_INFO << "Traffic engineering actions: "
            << trafficEngineeringActions << "\n";

    EV_INFO << "Final Best Effort shaping rate: "
            << currentBestEffortRate / 1e6 << " Mbps\n";

    EV_INFO << "============================================\n";

    for (int i = 0; i < 3; i++) {
        std::string prefix = names[i];

        recordScalar(
            (prefix + "_throughput_Mbps").c_str(),
            throughput[i]);

        recordScalar(
            (prefix + "_received_packets").c_str(),
            (double)receivedPackets[i]);

        recordScalar(
            (prefix + "_received_bytes").c_str(),
            (double)receivedBytes[i]);

        recordScalar(
            (prefix + "_SLA_violations").c_str(),
            (double)slaViolations[i]);
    }

    recordScalar("unknown_packets",
                 (double)unknownPackets);

    recordScalar("unknown_bytes",
                 (double)unknownBytes);

    recordScalar("mismatched_packets",
                 (double)mismatchedPackets);

    recordScalar("traffic_engineering_actions",
                 (double)trafficEngineeringActions);

    recordScalar("final_best_effort_rate_bps",
                 currentBestEffortRate);
}
