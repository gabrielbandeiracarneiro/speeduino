# Speeduino Diagnostics & High-Speed Logger

A Python application that replicates the "Diagnostics & High Speed Loggers" functionality from TunerStudio (paid version) for Speeduino ECU.

## Features

- **Real-time RPM Waveform Visualization** - View tooth-by-tooth RPM variation from the trigger wheel
- **High-Speed Tooth Logger** - Capture 127 tooth intervals at microsecond resolution
- **Composite Logger Support** - Dual trigger pattern visualization (crank + cam)
- **Live Data Monitoring** - Real-time engine parameters (RPM, MAP, TPS, CLT, IAT, AFR, etc.)
- **Trigger Wheel Analysis** - Detect missing teeth, sync issues, and trigger edge problems
- **Statistics** - Min/Max/Avg RPM, interval analysis, RPM spread

## Requirements

- Python 3.8+
- Speeduino ECU with firmware supporting tooth logger (Speeduino 2024+)
- USB/Serial connection to ECU

## Installation

```bash
cd speeduino_diagnostics
pip install -r requirements.txt
```

## Usage

### Quick Start

```bash
python run.py
```

Or directly:

```bash
python main.py
```

### Connecting to ECU

1. Select the correct COM port (auto-detected)
2. Set baud rate (default: 115200)
3. Configure trigger wheel:
   - **Total Teeth**: Total teeth on trigger wheel including missing (e.g., 36 for 36-2)
   - **Missing Teeth**: Number of missing teeth (e.g., 2 for 36-2)
   - **Composite Logger**: Enable for dual trigger patterns (crank + cam)
4. Click "Connect"

### Capturing Tooth Log

1. **Single Capture**: Click "Single Capture" button for one-shot acquisition
2. **Auto Polling**: Enable "Auto Polling" for continuous captures at specified interval

### Understanding the Visualization

#### RPM Waveform Tab
- **Blue line**: RPM calculated per tooth interval
- **Red dashed line**: Average RPM
- **X-axis**: Tooth index (0-126)
- **Y-axis**: RPM value

#### Tooth Intervals
- **Orange line**: Raw tooth intervals in microseconds
- Useful for detecting trigger wheel damage, missing teeth, or sensor issues

#### Composite Logger (when enabled)
- Shows trigger status for each tooth:
  - Primary trigger (crank)
  - Secondary trigger (cam 1)
  - Tertiary trigger (cam 2)
  - Trigger edge (rising/falling)
  - Sync status
  - Engine cycle (1st/2nd revolution)

### Interpreting Results

| Pattern | Indication |
|---------|------------|
| Flat RPM line | Stable engine speed |
| Periodic dips | Missing tooth gap (normal for 36-2, 60-2, etc.) |
| Random spikes | Trigger noise, loose sensor, damaged wheel |
| Sync loss markers | Cam/crank correlation issues |
| Alternating high/low | Uneven tooth spacing, dual trigger misalignment |

## Protocol Details

This application implements the Speeduino serial protocol:

- **Command 'H'**: Start tooth logger
- **Command 'T'**: Request tooth log data (127 × uint32_t intervals in µs)
- **Command 'h'**: Stop tooth logger
- **Command 'J'/'j'**: Start/stop composite logger
- **Command 'r' (0x30)**: Request live data stream

All communications use:
- Little-endian byte order
- CRC32 (polynomial 0x04C11DB7, init 0xFFFFFFFF, reflect in/out, xorout 0xFFFFFFFF)
- Packet format: `[length:2][command:1][payload...][crc32:4]`

## Troubleshooting

### Connection Issues
- Verify ECU is powered and USB connected
- Check correct COM port in Device Manager
- Ensure no other software (TunerStudio) is using the port
- Try different baud rates (115200 is standard)

### No Tooth Data
- Engine must be cranking/running for tooth logger to capture data
- Verify trigger wheel configuration matches your setup
- Check that tooth logger is supported in your firmware version

### Incomplete Data
- Increase poll interval if getting timeouts
- Check USB cable quality
- Ensure ECU has sufficient CPU time (not overloaded with other logging)

## Building Executable (Windows)

```bash
pip install pyinstaller
pyinstaller --onefile --windowed --name "SpeeduinoDiagnostics" main.py
```

The executable will be in `dist/SpeeduinoDiagnostics.exe`

## License

MIT License - Part of the Speeduino project ecosystem.

## Credits

Based on the Speeduino serial protocol implementation by Josh Stewart and contributors.
Inspired by TunerStudio's Diagnostics & High Speed Loggers feature.