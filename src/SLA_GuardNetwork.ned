
package sla_guard;

import inet.node.inet.StandardHost;
import inet.node.ethernet.EthernetSwitch;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import inet.common.scenario.ScenarioManager;
import sla_guard.controller.SlaGuardController;

channel EthernetCable extends ned.DatarateChannel
{
    datarate = 100Mbps;
    delay = 100ns;
}

channel EthernetBackboneCable extends ned.DatarateChannel
{
    datarate = 100Mbps;
    delay = 100ns;
}

network SLA_GuardNetwork
{
    @display("bgb=1445,1140");

    submodules:
        slaGuard: SlaGuardController {
            @display("p=700,350;i=block/control");
        }

        scenarioManager: ScenarioManager {
            @display("p=700,150;i=block/control");
        }

        configurator: Ipv4NetworkConfigurator {
            @display("p=100,100");
        }

        spine1: EthernetSwitch {
            @display("p=350,150");
        }

        spine2: EthernetSwitch {
            @display("p=968,168");
        }

        leaf1: EthernetSwitch {
            @display("p=398,581");
        }

        leaf2: EthernetSwitch {
            @display("p=896,548");
        }

        host1: StandardHost { @display("p=197,893"); }
        host2: StandardHost { @display("p=348,867"); }
        host3: StandardHost { @display("p=498,893"); }
        host4: StandardHost { @display("p=649,893"); }

        host5: StandardHost { @display("p=939,893"); }
        host6: StandardHost { @display("p=1079,893"); }
        host7: StandardHost { @display("p=1219,893"); }
        host8: StandardHost { @display("p=1362,893"); }

    connections:
        // Backbone links
        leaf1.ethg++ <--> EthernetBackboneCable <--> spine1.ethg++;
        leaf1.ethg++ <--> EthernetBackboneCable <--> spine2.ethg++;

        leaf2.ethg++ <--> EthernetBackboneCable <--> spine1.ethg++;
        leaf2.ethg++ <--> EthernetBackboneCable <--> spine2.ethg++;

        // Leaf 1 access links
        host1.ethg++ <--> EthernetCable <--> leaf1.ethg++;
        host2.ethg++ <--> EthernetCable <--> leaf1.ethg++;
        host3.ethg++ <--> EthernetCable <--> leaf1.ethg++;
        host4.ethg++ <--> EthernetCable <--> leaf1.ethg++;

        // Leaf 2 access links
        host5.ethg++ <--> EthernetCable <--> leaf2.ethg++;
        host6.ethg++ <--> EthernetCable <--> leaf2.ethg++;
        host7.ethg++ <--> EthernetCable <--> leaf2.ethg++;
        host8.ethg++ <--> EthernetCable <--> leaf2.ethg++;
}