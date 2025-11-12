# DSL Physical Layer

## Overview

The DSL physical layer implements satellite-side LoRa radio for receiving uplinks from IoT terminals and transmitting downlink beacons/data.

## Architecture

```
_10_Physical/
├── Sat_Dsl_Phy_LoRaRadio: Satellite LoRa radio
└── Sat_Dsl_Phy.ned: DSL PHY configuration
```

**Key Components:**

- **Sat_Dsl_Phy_LoRaRadio**: Satellite LoRa transceiver
  - Higher TX power than terminals (27-30 dBm)
  - Multi-SF reception capability
  - Downlink beacon transmission
  - Parallel uplink reception

## Radio Characteristics

- **Frequency**: ISM bands (868 MHz, 915 MHz)
- **Modulation**: LoRa SF7-SF12
- **TX Power**: 27-30 dBm (satellite) vs 14 dBm (terminal)
- **Reception**: Can decode multiple SFs simultaneously

## Configuration

```ini
*.satellite[*].dsl.radio.typename = "Sat_Dsl_Phy_LoRaRadio"
*.satellite[*].dsl.radio.transmitter.power = 27dBm
*.satellite[*].dsl.radio.receiver.sensitivity = -130dBm
*.satellite[*].dsl.radio.centerFrequency = 868MHz
```

## Implementation Details

- Multi-SF reception enables concurrent terminal communications
- Capture effect resolves collisions (stronger signal wins)
- Beacon broadcast for terminal synchronization
- Coordinates with DSL MAC for uplink scheduling
