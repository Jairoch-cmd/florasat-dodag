# Architecture Overview

```
florasat-v3-edu/
├── src/
│   ├── Global/
│   │   ├── Base/
│   │   ├── Channel/
│   │   ├── Constellation_Creator/
│   │   ├── Medium/
│   │   │   └── DSL/
│   │   ├── Messages/
│   │   │   ├── _10_Physical/
│   │   │   ├── _20_Data_Link/
│   │   │   ├── _30_Network/
│   │   │   └── _40_Application/
│   │   ├── Mobility/
│   │   ├── Statistics/
│   │   ├── Topology_Control/
│   │   ├── Transceiver/
│   │   └── Utilities/
│   │       ├── Routing_Core/
│   │       ├── libnorad/
│   │       └── utils/
│   └── Nodes/
│       ├── _10_Terminal/
│       │   ├── Ter.cc / Ter.h
│       │   ├── _10_Physical/
│       │   ├── _20_Data_Link/
│       │   ├── _30_Network/
│       │   ├── _40_Application/
│       │   ├── _50_Energy/
│       │   └── _60_Mobility/
│       ├── _20_Satellite/
│       │   ├── Sat.cc / Sat.h
│       │   ├── DSL/
│       │   │   ├── _10_Physical/
│       │   │   └── _20_Data_Link/
│       │   │       └── Mac/
│       │   ├── GSL/
│       │   │   ├── _10_Physical/
│       │   │   └── _20_Data_Link/
│       │   │       └── Mac/
│       │   ├── ISL/
│       │   │   ├── _10_Physical/
│       │   │   └── _20_Data_Link/
│       │   │       └── Mac/
│       │   ├── _30_Network/
│       │   ├── _40_Application/
│       │   ├── _50_Energy/
│       │   └── _60_Mobility/
│       ├── _30_Station/
│       │   ├── Sta.cc / Sta.h
│       │   ├── _10_Physical/
│       │   ├── _20_Data_Link/
│       │   ├── _30_Network/
│       │   ├── _40_Application/
│       │   ├── _50_Energy/
│       │   └── _60_Mobility/
│       └── _40_Server/
│           ├── _10_Physical/
│           ├── _20_Data_Link/
│           ├── _30_Network/
│           ├── _40_Application/
│           ├── _50_Energy/
│           └── _60_Mobility/
├── simulations/
│   ├── Test_Global/
│   └── package.ned
├── Makefile
├── README.md
└── ...
```

- Each node type (Terminal, Satellite, Station, Server) is organized by OSI layers.
- Satellites are further split into DSL, GSL, and ISL submodules, each with their own physical and data link layers.
- The `Global` directory contains shared logic for medium, messages, mobility, statistics, utilities, and more.
- The `simulations` directory contains scenario definitions and configuration.

