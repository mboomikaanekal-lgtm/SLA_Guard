
package sla_guard.controller;

simple SlaGuardController
{
    parameters:
        double monitoringInterval @unit(s) = default(1s);

        double trafficEngineeringThreshold = default(0.85);

        double bestEffortLimit @unit(bps) = default(60Mbps);

        double adaptiveBestEffortRate @unit(bps) = default(50Mbps);

        double linkCapacity @unit(bps) = default(100Mbps);

        double trafficStartTime @unit(s) = default(35s);

        double trafficStopTime @unit(s) = default(45s);

        @display("i=block/control");
}