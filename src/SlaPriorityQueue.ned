
package sla_guard;

import inet.queueing.contract.IPacketQueue;
import inet.queueing.queue.CompoundPacketQueueBase;
import inet.queueing.queue.DropTailQueue;
import inet.networklayer.diffserv.MultiFieldClassifier;
import inet.queueing.scheduler.PriorityScheduler;
import inet.queueing.server.PacketServer;

module SlaPriorityQueue extends CompoundPacketQueueBase like IPacketQueue
{
    parameters:
        @display("i=block/queue");

    submodules:
        classifier: MultiFieldClassifier {
            @display("p=150,200");
        }

        goldQueue: DropTailQueue {
            parameters:
                packetCapacity = 1000;
            @display("p=350,80");
        }

        silverQueue: DropTailQueue {
            parameters:
                packetCapacity = 1000;
            @display("p=350,170");
        }

        bestEffortInputQueue: DropTailQueue {
            parameters:
                packetCapacity = 1000;
            @display("p=350,280");
        }

        bestEffortServer: PacketServer {
            parameters:
                processingBitrate = 60Mbps;
                processingTime = 0s;
            @display("p=550,280");
        }

        bestEffortOutputQueue: DropTailQueue {
            parameters:
                packetCapacity = 1000;
            @display("p=750,280");
        }

        scheduler: PriorityScheduler {
            @display("p=950,180");
        }

    connections:
        in --> classifier.in;

        // GOLD: highest priority
        classifier.out++ --> goldQueue.in;

        // SILVER: second priority
        classifier.out++ --> silverQueue.in;

        // BEST EFFORT: rate limited by PacketServer
        classifier.defaultOut --> bestEffortInputQueue.in;

        bestEffortInputQueue.out --> bestEffortServer.in;

        bestEffortServer.out --> bestEffortOutputQueue.in;

        // Priority scheduler
        goldQueue.out --> scheduler.in++;
        silverQueue.out --> scheduler.in++;
        bestEffortOutputQueue.out --> scheduler.in++;

        scheduler.out --> out;
}
