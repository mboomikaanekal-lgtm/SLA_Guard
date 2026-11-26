
#ifndef __SLAGUARDCONTROLLER_H
#define __SLAGUARDCONTROLLER_H

#include <omnetpp.h>

using namespace omnetpp;

class SlaGuardController : public cSimpleModule, public cListener
{
  private:
    cMessage *monitorTimer = nullptr;

    simtime_t monitoringInterval;
    simtime_t lastMonitorTime;

    double trafficEngineeringThreshold = 0.85;
    double bestEffortLimit = 60e6;
    double adaptiveBestEffortRate = 50e6;
    double linkCapacity = 100e6;

    double goldMinimum = 40.0;
    double silverMinimum = 30.0;

    double trafficStartTime = 35.0;
    double trafficStopTime = 45.0;

    // Total received traffic
    long long receivedBytes[3] = {0, 0, 0};
    long long receivedPackets[3] = {0, 0, 0};

    // Traffic received during the current monitoring interval
    long long intervalBytes[3] = {0, 0, 0};
    long long intervalPackets[3] = {0, 0, 0};

    // SLA violation counters
    long long slaViolations[3] = {0, 0, 0};

    // Packet classification errors
    long long unknownBytes = 0;
    long long unknownPackets = 0;
    long long mismatchedPackets = 0;

    // Adaptive traffic-engineering statistics
    long long trafficEngineeringActions = 0;
    double currentBestEffortRate = 60e6;

    cModule *receiverApps[3] = {nullptr, nullptr, nullptr};

    void applyBestEffortRate(double rateBps);
    void performTrafficEngineering(double aggregateMbps);
    void resetIntervalCounters();

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

  public:
    virtual void receiveSignal(
        cComponent *source,
        simsignal_t signalID,
        cObject *obj,
        cObject *details) override;
};

#endif
