# Base Classes

## Overview

The Base folder contains abstract base classes and interfaces for physical, data link, and network layers, promoting code reuse across node types.

## Architecture

```
Base/
├── _10_Physical/: Base radio and PHY interfaces
├── _20_Data_Link/: Base_MacProtocol and MAC abstractions
└── _30_Network/: Base_Routing and packet forwarding interfaces
```

**Key Components:**

- **_10_Physical/**: PHY layer base classes for radio modules
- **_20_Data_Link/**: `Base_MacProtocol` - common MAC functionality (queuing, FSMA state machines)
- **_30_Network/**: `Base_Routing` - routing algorithm interface

## Usage Pattern

Node-specific implementations inherit from base classes:
```cpp
class Ter_Dlk_kMac : public Base_MacProtocol {
    // Terminal-specific MAC logic
};

class StoreAndForward : public Base_Routing {
    // Satellite routing logic
};
```

## Implementation Details

- Base classes handle common tasks (message dispatch, statistics)
- Virtual methods define customization points
- Integrates with INET base classes (e.g., `MacProtocolBase`, `RoutingProtocolBase`)
- Enforces consistent interfaces across terminal/satellite/station nodes
