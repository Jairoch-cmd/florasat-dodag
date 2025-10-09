# Architecture Overview

```
florasat-v3-edu/
├── florasat.ned
├── src/
│   ├── Global/
│   │   ├── Medium/
│   │   └── Utilities/
│   │       ├── LayerForwarder.cc
│   │       ├── LayerForwarder.h
│   │       └── LayerForwarder.ned
│   └── Nodes/
│       ├── _10_Terminal/
│       │   ├── terminal.ned
│       │   ├── _10_Physical/
│       │   │   └── ter-phy.ned
│       │   ├── _20_Data_Link/
│       │   │   ├── ter-dlk.ned
│       │   │   └── Mac/
│       │   │       ├── ter-dlk-mac-kmac.cc
│       │   │       ├── ter-dlk-mac-kmac.h
│       │   │       └── ter-dlk-mac-kmac.ned
│       │   ├── _30_Network/
│       │   │   └── ter-net.ned
│       │   ├── _40_Application/
│       │   │   └── ter-app.ned
│       │   ├── _50_Energy/
│       │   │   └── ter-eng.ned
│       │   └── _60_Mobility/
│       │       └── ter-mob.ned
│       ├── _20_Satellite/
│       │   ├── satellite.ned
│       │   ├── _10_Physical/
│       │   │   └── sat-phy.ned
│       │   ├── _20_Data_Link/
│       │   │   └── Mac/
│       │   │       └── sat-link-mac-kmac.ned
│       │   ├── _30_Network/
│       │   │   └── sat-net.ned
│       │   ├── _40_Application/
│       │   │   └── satellite-application-layer.ned
│       │   ├── _50_Energy/
│       │   │   └── satellite-energy.ned
│       │   └── _60_Mobility/
│       │       └── satellite-mobility.ned
│       ├── _30_Station/
│       │   ├── station.ned
│       │   ├── _10_Physical/
│       │   │   └── station-physical-layer.ned
│       │   ├── _20_Data_Link/
│       │   │   └── station-data-link-layer.ned
│       │   ├── _30_Network/
│       │   │   └── station-network-layer.ned
│       │   ├── _40_Application/
│       │   │   └── station-application-layer.ned
│       │   ├── _50_Energy/
│       │   │   └── station-energy.ned
│       │   └── _60_Mobility/
│       │       └── station-mobility.ned
│       └── _40_Server/
│           ├── server.ned
│           ├── _10_Physical/
│           │   └── server-physical-layer.ned
│           ├── _20_Data_Link/
│           │   └── server-data-link-layer.ned
│           ├── _30_Network/
│           │   └── server-network-layer.ned
│           ├── _40_Application/
│           │   └── server-application-layer.ned
│           ├── _50_Energy/
│           │   └── server-energy.ned
│           └── _60_Mobility/
│               └── server-mobility.ned
└── simulations/
```

