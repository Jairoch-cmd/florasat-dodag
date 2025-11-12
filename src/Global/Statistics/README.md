# Statistics Collection

## Overview

The Statistics folder provides packet-level recording and metrics collection for network performance analysis.

## Architecture

```
Statistics/
└── PacketRecorder: Logs packet events and queue states
```

**Key Components:**

- **PacketRecorder**: Central statistics collector
  - Records packet transmissions, receptions, drops
  - Logs routing decisions and hop counts
  - Tracks queue sizes and buffer occupancy
  - Exports data to CSV files for post-processing

## Collected Metrics

- **Packet Stats**: Source, destination, size, timestamp, drop reason
- **Routing Info**: Hop list, delay, path taken
- **Queue Stats**: Buffer occupancy per satellite, queue depth over time

## Usage

Statistics are automatically recorded when enabled in `.ini`:
```ini
*.packetRecorder.enabled = true
*.packetRecorder.outputFile = "results/packets.csv"
```

## Implementation Details

- Captures packets via OMNeT++ signals (`packetSentSignal`, `packetDroppedSignal`)
- Writes timestamped entries to `fileStats`, `fileRoutes`, `fileQueue`
- Reads `Net_CstRoutingTag` for routing metadata
- Integrates with INET's packet tagging system
