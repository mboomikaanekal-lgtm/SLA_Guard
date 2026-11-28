# SLA-GUARD
### Simulation-Based SLA-Aware Traffic Engineering and Link-Failure Evaluation

## Overview

SLA-GUARD is a network simulation project developed using **OMNeT++ 6.5.0 and INET 4.7.0**. It focuses on monitoring multiple traffic classes, evaluating Service Level Agreement (SLA) performance, and studying traffic behaviour during network link failures.

The project uses a small Leaf-Spine network topology with two spine switches, two leaf switches, and eight hosts. It evaluates three traffic classes: Gold, Silver, and Best Effort.

The main objective is to understand how differentiated network traffic behaves under normal conditions and during link failure and recovery.

## Problem Statement

In multi-tenant networks, multiple users share the same network resources. Unequal bandwidth usage, network congestion, and link failures can affect service quality and cause SLA violations.

SLA-GUARD addresses this problem by simulating traffic classification, SLA monitoring, traffic-management actions, and link-failure evaluation.

## Objectives

- Design a Leaf-Spine network topology.
- Simulate Gold, Silver, and Best Effort traffic.
- Classify and monitor different traffic classes.
- Measure received packets, bytes, and throughput.
- Evaluate SLA violations.
- Perform and analyse a backbone-link failure and recovery scenario.
- Compare network performance under normal and failure conditions.

## Network Architecture

The simulated network consists of:

- 2 Spine switches
- 2 Leaf switches
- 8 end hosts
- Redundant Leaf-to-Spine connections
- A controller module for traffic monitoring and SLA evaluation

### Traffic Classes

| Traffic Class | Source | Destination | UDP Port | DSCP |
|---|---|---|---:|---:|
| Gold | Host1 | Host8 | 5000 | 46 |
| Silver | Host2 | Host7 | 5001 | 26 |
| Best Effort | Host3 | Host6 | 5002 | 0 |

**Traffic priority:**
1. Gold – High priority
2. Silver – Medium priority
3. Best Effort – Lower priority

## Technologies Used

| Technology | Purpose |
|---|---|
| OMNeT++ 6.5.0 | Network simulation environment |
| INET 4.7.0 | Network protocols and simulation components |
| NED | Network topology and module definitions |
| C++ | Controller implementation |
| Python 3 | Result processing and report generation |
| UDP | Traffic generation and communication |

## Project Structure

```text
SLA_Guard/
│
├── src/
│   ├── SLA_GuardNetwork.ned
│   ├── SlaPriorityQueue.ned
│   │
│   └── controller/
│       ├── SlaGuardController.ned
│       ├── SlaGuardController.h
│       └── SlaGuardController.cc
│
├── simulations/
│   ├── omnetpp.ini
│   ├── omnetpp_link_failure.ini
│   │
│   └── results/
│       └── FINAL_REPORT/
│           ├── generate_report.py
│           ├── comparison_results.csv
│           ├── per_second_traffic.csv
│           ├── PROJECT_RESULTS_SUMMARY.txt
│           └── Generated graphs
│
└── README.md
```

*Note: The displayed structure is a simplified overview. Refer to the actual repository for the complete directory structure.*

## Implementation Details

### 1. Network Topology

**File:** `SLA_GuardNetwork.ned`

Defines the Leaf-Spine network containing two spine switches, two leaf switches, eight hosts, and their communication links.

### 2. Traffic Configuration

**File:** `simulations/omnetpp.ini`

Configures UDP traffic applications, source and destination hosts, destination ports, DSCP values, and simulation settings.

### 3. Traffic Classification and Queuing

**File:** `SlaPriorityQueue.ned`

Defines packet classification and queue components for Gold, Silver, and Best Effort traffic using INET modules.

### 4. Controller Implementation

**Files:**
- `SlaGuardController.ned`
- `SlaGuardController.h`
- `SlaGuardController.cc`

The controller module implements traffic monitoring, packet and byte accounting, throughput measurement, SLA evaluation, traffic-engineering actions, and result reporting.

### 5. Link Failure and Recovery

**File:** `simulations/omnetpp_link_failure.ini`

Configures a backbone-link failure experiment:

- At 40 seconds: Leaf1-to-Spine1 link is disabled.
- At 43 seconds: The link is enabled again.
- Traffic reception is analysed before, during, and after the interruption.

### 6. Result Generation

**File:** `simulations/results/FINAL_REPORT/generate_report.py`

Processes simulation results and generates CSV files, performance graphs, and a summary report.

## Simulation Environment

The project was evaluated using:

- OMNeT++ 6.5.0
- INET 4.7.0
- Normal network operation
- Backbone-link failure and recovery scenario

## Experimental Results

### Normal Baseline

| Traffic Class | Throughput | SLA Violations |
|---|---:|---:|
| Gold | 40.84992 Mbps | 0 |
| Silver | 30.47520 Mbps | 0 |
| Best Effort | 23.45760 Mbps | 0 |

### Link-Failure Experiment

| Traffic Class | Throughput | SLA Violations |
|---|---:|---:|
| Gold | 28.59360 Mbps | 3 |
| Silver | 21.33216 Mbps | 3 |
| Best Effort | 16.41984 Mbps | 0 |

### Additional Controller Metrics

| Metric | Result |
|---|---:|
| Traffic-engineering actions during failure run | 3 |
| Final Best Effort shaping rate | 50 Mbps |
| Unknown packets | 0 |
| Mismatched packets | 0 |

### Result Analysis

- Normal operation recorded zero SLA violations across all three traffic classes.
- During the link-failure experiment, Gold and Silver each recorded three SLA violations.
- Traffic reception dropped around the configured failure time.
- Traffic reception resumed after the link was re-enabled.
- The failure experiment demonstrated the impact of link interruption on network performance.

## How to Run the Project

### Prerequisites

Install the following:

1. OMNeT++ 6.5.0
2. INET 4.7.0
3. A compatible C++ build environment
4. Python 3 for report generation

### Setup

1. Install and configure OMNeT++.
2. Install INET 4.7.0 and configure it in the OMNeT++ workspace.
3. Import the SLA_Guard project into the OMNeT++ IDE.
4. Ensure the INET project reference is configured correctly.
5. Build the project.

### Run the Normal Simulation

1. Open the project in OMNeT++ IDE.
2. Open `simulations/omnetpp.ini`.
3. Select the required simulation configuration.
4. Run the simulation using Qtenv or Cmdenv.
5. Observe packet movement and controller output.

### Run the Link-Failure Simulation

1. Open `simulations/omnetpp_link_failure.ini`.
2. Select the failure scenario.
3. Run the simulation.
4. Observe the link interruption at 40 seconds.
5. Observe traffic reception after the link is enabled again at 43 seconds.
6. Analyse the controller output and generated results.

*Exact build and run commands depend on the project's configured Makefile and OMNeT++ workspace.*

## Limitations

- The evaluation uses a simulated network rather than a production cloud network.
- The topology is limited to a small Leaf-Spine network.
- The failure experiment evaluates a single backbone-link failure.
- Traffic is synthetically generated.
- Real Open vSwitch and Mininet line-rate testing is not included in the evaluated implementation.
- The simulation results do not establish real hardware performance.

## Future Enhancements

- Integrate the controller with Mininet and Open vSwitch.
- Evaluate performance using real packet traffic.
- Extend the topology to larger networks.
- Evaluate multiple simultaneous link failures.
- Improve dynamic traffic engineering and recovery mechanisms.
- Add extended monitoring and visualisation.

## Conclusion

SLA-GUARD demonstrates simulation-based traffic differentiation, SLA monitoring, traffic-engineering activity, and link-failure evaluation in a Leaf-Spine network.

The experiments show how network performance changes between normal operation and a controlled link-failure scenario. The project provides a foundation for further development of automated SLA-aware network management.

## Authors

Developed as an academic project in the field of Computer Science and Engineering.

**Project:** SLA-GUARD  
**Platform:** OMNeT++ 6.5.0 with INET 4.7.0  
**Repository:** https://github.com/mboomikaanekal-lgtm/SLA_Guard
