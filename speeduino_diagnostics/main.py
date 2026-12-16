#!/usr/bin/env python3
"""
Speeduino Diagnostics & High-Speed Logger Visualizer

A Python application that connects to Speeduino ECU via serial and visualizes
the RPM signal using the tooth logger (high-speed trigger data), similar to
TunerStudio's "Diagnostics & High Speed Loggers" feature.

Features:
- Real-time RPM waveform visualization
- Tooth interval analysis
- Composite logger support (dual trigger patterns)
- Live data monitoring
- Connection management
"""

import sys
import time
import logging
from typing import Optional, List
from dataclasses import dataclass
from collections import deque

import serial.tools.list_ports
from PyQt6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QVBoxLayout, QHBoxLayout,
    QPushButton, QComboBox, QLabel, QGroupBox, QGridLayout,
    QCheckBox, QSpinBox, QDoubleSpinBox, QTextEdit, QSplitter,
    QMessageBox, QStatusBar, QTabWidget, QProgressBar
)
from PyQt6.QtCore import QTimer, Qt, QThread, pyqtSignal, QObject
from PyQt6.QtGui import QFont, QColor
import pyqtgraph as pg
import numpy as np

from speeduino_protocol import (
    SpeeduinoProtocol, SerialReturnCode, TOOTH_LOG_SIZE,
    calculate_rpm_from_tooth_intervals, decode_composite_status
)

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

# PyQtGraph configuration
pg.setConfigOptions(antialias=True, background='w', foreground='k')


@dataclass
class ToothLogData:
    """Container for tooth logger data"""
    intervals: List[int]          # Tooth intervals in microseconds
    rpm_values: List[float]       # Calculated RPM per tooth
    timestamp: float              # Acquisition timestamp
    composite_status: Optional[List[int]] = None  # Composite logger status bytes


class SerialWorker(QObject):
    """Worker thread for serial communication"""
    
    # Signals
    tooth_log_received = pyqtSignal(object)  # ToothLogData
    live_data_received = pyqtSignal(object)  # dict
    connection_status = pyqtSignal(bool, str)  # connected, message
    error_occurred = pyqtSignal(str)
    log_message = pyqtSignal(str)
    
    def __init__(self):
        super().__init__()
        self.protocol: Optional[SpeeduinoProtocol] = None
        self._running = False
        self._auto_poll = False
        self._poll_interval = 100  # ms
        self._trigger_teeth = 36
        self._missing_teeth = 2
        self._use_composite = False
    
    def connect(self, port: str, baudrate: int = 115200) -> bool:
        """Connect to ECU"""
        self.protocol = SpeeduinoProtocol(port, baudrate)
        if self.protocol.connect():
            # Test communication
            if self.protocol.test_comms():
                version = self.protocol.get_version()
                product = self.protocol.get_product_string()
                code_ver = self.protocol.get_code_version()
                msg = f"Connected: {product} v{code_ver} (Protocol v{version})"
                self.connection_status.emit(True, msg)
                self.log_message.emit(msg)
                return True
            else:
                self.protocol.disconnect()
                self.protocol = None
                self.connection_status.emit(False, "Communication test failed")
                return False
        else:
            self.connection_status.emit(False, "Failed to open serial port")
            return False
    
    def disconnect(self):
        """Disconnect from ECU"""
        self._running = False
        if self.protocol:
            self.protocol.disconnect()
            self.protocol = None
        self.connection_status.emit(False, "Disconnected")
    
    def set_polling(self, enabled: bool, interval_ms: int = 100):
        """Enable/disable auto polling"""
        self._auto_poll = enabled
        self._poll_interval = interval_ms
    
    def set_trigger_config(self, trigger_teeth: int, missing_teeth: int):
        """Set trigger wheel configuration"""
        self._trigger_teeth = trigger_teeth
        self._missing_teeth = missing_teeth
    
    def set_composite_mode(self, enabled: bool):
        """Enable/disable composite logger mode"""
        self._use_composite = enabled
    
    def request_tooth_log(self):
        """Request a single tooth log capture"""
        if not self.protocol:
            return
        
        # Start tooth logger
        if not self.protocol.start_tooth_logger():
            self.error_occurred.emit("Failed to start tooth logger")
            return
        
        # Wait a bit for data to accumulate
        time.sleep(0.1)
        
        # Request the log
        if self._use_composite:
            result = self.protocol.request_composite_log()
            if result:
                intervals, composite_status = result
                rpm_values = calculate_rpm_from_tooth_intervals(
                    intervals, self._trigger_teeth, self._missing_teeth
                )
                data = ToothLogData(
                    intervals=intervals,
                    rpm_values=rpm_values,
                    timestamp=time.time(),
                    composite_status=composite_status
                )
                self.tooth_log_received.emit(data)
        else:
            intervals = self.protocol.request_tooth_log()
            if intervals:
                rpm_values = calculate_rpm_from_tooth_intervals(
                    intervals, self._trigger_teeth, self._missing_teeth
                )
                data = ToothLogData(
                    intervals=intervals,
                    rpm_values=rpm_values,
                    timestamp=time.time()
                )
                self.tooth_log_received.emit(data)
        
        # Stop tooth logger
        self.protocol.stop_tooth_logger()
    
    def request_live_data(self):
        """Request live data from ECU"""
        if not self.protocol:
            return
        
        data = self.protocol.request_live_data()
        if data:
            # Parse live data (simplified - just extract key values)
            # The actual format depends on the LOG_ENTRY_SIZE and TS ini configuration
            self.live_data_received.emit({'raw': data, 'timestamp': time.time()})
    
    def run_polling_loop(self):
        """Main polling loop (run in separate thread)"""
        self._running = True
        while self._running and self.protocol:
            try:
                if self._auto_poll:
                    self.request_tooth_log()
                time.sleep(self._poll_interval / 1000.0)
            except Exception as e:
                self.error_occurred.emit(f"Polling error: {e}")
                break


class RPMWaveformWidget(QWidget):
    """Widget for displaying RPM waveform from tooth logger data"""
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.layout = QVBoxLayout(self)
        
        # Plot widget
        self.plot_widget = pg.PlotWidget(title="RPM Waveform (Tooth Logger)")
        self.plot_widget.setLabel('left', 'RPM')
        self.plot_widget.setLabel('bottom', 'Tooth Index')
        self.plot_widget.showGrid(x=True, y=True, alpha=0.3)
        self.plot_widget.setMouseEnabled(x=True, y=True)
        
        # Plot curves
        self.rpm_curve = self.plot_widget.plot(
            pen=pg.mkPen(color='#1f77b4', width=2),
            symbol='o', symbolSize=4, symbolBrush='#1f77b4'
        )
        
        # Average RPM line
        self.avg_line = pg.InfiniteLine(
            angle=0, pen=pg.mkPen(color='r', style=Qt.PenStyle.DashLine, width=1),
            label='Avg: {value:.0f} RPM', labelOpts={'color': 'r', 'position': 0.95}
        )
        self.plot_widget.addItem(self.avg_line)
        
        self.layout.addWidget(self.plot_widget)
        
        # Tooth interval plot (second tab)
        self.interval_plot = pg.PlotWidget(title="Tooth Intervals")
        self.interval_plot.setLabel('left', 'Interval (µs)')
        self.interval_plot.setLabel('bottom', 'Tooth Index')
        self.interval_plot.showGrid(x=True, y=True, alpha=0.3)
        self.interval_curve = self.interval_plot.plot(
            pen=pg.mkPen(color='#ff7f0e', width=2),
            symbol='o', symbolSize=4, symbolBrush='#ff7f0e'
        )
        
        # Composite status plot
        self.composite_plot = pg.PlotWidget(title="Composite Trigger Status")
        self.composite_plot.setLabel('left', 'Status')
        self.composite_plot.setLabel('bottom', 'Tooth Index')
        self.composite_plot.showGrid(x=True, y=True, alpha=0.3)
        self.composite_curves = {}
        
        # Statistics labels
        self.stats_layout = QGridLayout()
        self.stats_labels = {}
        stats = ['Min RPM', 'Max RPM', 'Avg RPM', 'RPM Spread', 'Min Interval', 'Max Interval', 'Avg Interval']
        for i, stat in enumerate(stats):
            label = QLabel(f"{stat}:")
            value = QLabel("--")
            value.setFont(QFont("Monospace", 10))
            self.stats_layout.addWidget(label, i // 4, (i % 4) * 2)
            self.stats_layout.addWidget(value, i // 4, (i % 4) * 2 + 1)
            self.stats_labels[stat] = value
        
        stats_group = QGroupBox("Statistics")
        stats_group.setLayout(self.stats_layout)
        self.layout.addWidget(stats_group)
        
        self.current_data: Optional[ToothLogData] = None
    
    def update_data(self, data: ToothLogData):
        """Update plots with new tooth log data"""
        self.current_data = data
        
        if not data.intervals:
            return
        
        # Filter out zero intervals
        valid_indices = [i for i, v in enumerate(data.intervals) if v > 0]
        if not valid_indices:
            return
        
        valid_intervals = [data.intervals[i] for i in valid_indices]
        valid_rpm = [data.rpm_values[i] for i in valid_indices]
        x_vals = list(valid_indices)
        
        # Update RPM waveform
        self.rpm_curve.setData(x_vals, valid_rpm)
        
        # Update average line
        avg_rpm = np.mean(valid_rpm) if valid_rpm else 0
        self.avg_line.setValue(avg_rpm)
        
        # Update interval plot
        self.interval_curve.setData(x_vals, valid_intervals)
        
        # Update composite status if available
        if data.composite_status:
            self._update_composite_plot(data.composite_status, valid_indices)
        
        # Update statistics
        self._update_statistics(valid_intervals, valid_rpm)
    
    def _update_composite_plot(self, composite_status: List[int], valid_indices: List[int]):
        """Update composite trigger status plot"""
        # Clear existing curves
        for curve in self.composite_curves.values():
            self.composite_plot.removeItem(curve)
        self.composite_curves.clear()
        
        # Decode status bits
        status_names = ['Primary', 'Secondary', 'Tertiary', 'Edge', 'Sync', 'Cycle']
        colors = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd', '#8c564b']
        
        for bit, (name, color) in enumerate(zip(status_names, colors)):
            y_vals = []
            x_vals = []
            for idx in valid_indices:
                if idx < len(composite_status):
                    status = decode_composite_status(composite_status[idx])
                    # Map status to bit value
                    bit_val = 0
                    if bit == 0 and status['primary_trigger']:
                        bit_val = 1
                    elif bit == 1 and status['secondary_trigger']:
                        bit_val = 1
                    elif bit == 2 and status['tertiary_trigger']:
                        bit_val = 1
                    elif bit == 3 and status['trigger_edge']:
                        bit_val = 1
                    elif bit == 4 and status['sync_status']:
                        bit_val = 1
                    elif bit == 5 and status['engine_cycle']:
                        bit_val = 1
                    
                    x_vals.append(idx)
                    y_vals.append(bit_val + bit * 1.2)  # Offset for visibility
            
            if x_vals:
                curve = self.composite_plot.plot(
                    x_vals, y_vals,
                    pen=pg.mkPen(color=color, width=2),
                    symbol='s', symbolSize=6, symbolBrush=color,
                    name=name
                )
                self.composite_curves[name] = curve
        
        self.composite_plot.addLegend()
        self.composite_plot.setYRange(-0.5, len(status_names) * 1.2)
    
    def _update_statistics(self, intervals: List[int], rpm_values: List[float]):
        """Update statistics labels"""
        if not intervals or not rpm_values:
            return
        
        self.stats_labels['Min RPM'].setText(f"{min(rpm_values):.0f}")
        self.stats_labels['Max RPM'].setText(f"{max(rpm_values):.0f}")
        self.stats_labels['Avg RPM'].setText(f"{np.mean(rpm_values):.0f}")
        self.stats_labels['RPM Spread'].setText(f"{max(rpm_values) - min(rpm_values):.0f}")
        self.stats_labels['Min Interval'].setText(f"{min(intervals)} µs")
        self.stats_labels['Max Interval'].setText(f"{max(intervals)} µs")
        self.stats_labels['Avg Interval'].setText(f"{np.mean(intervals):.0f} µs")


class LiveDataWidget(QWidget):
    """Widget for displaying live data from ECU"""
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.layout = QVBoxLayout(self)
        
        # Key live data values
        self.data_labels = {}
        key_data = [
            ('RPM', 'RPM'),
            ('MAP', 'kPa'),
            ('TPS', '%'),
            ('CLT', '°C'),
            ('IAT', '°C'),
            ('AFR', ''),
            ('Battery', 'V'),
            ('Advance', '°'),
            ('Dwell', 'ms'),
            ('Inj PW', 'µs'),
            ('Sync', ''),
            ('Run Time', 's'),
        ]
        
        grid = QGridLayout()
        for i, (name, unit) in enumerate(key_data):
            label = QLabel(f"{name}:")
            value = QLabel("--")
            value.setFont(QFont("Monospace", 12, QFont.Weight.Bold))
            if unit:
                value.setText(f"-- {unit}")
            grid.addWidget(label, i // 4, (i % 4) * 2)
            grid.addWidget(value, i // 4, (i % 4) * 2 + 1)
            self.data_labels[name] = (value, unit)
        
        group = QGroupBox("Live Data")
        group.setLayout(grid)
        self.layout.addWidget(group)
        
        # Raw data log
        self.raw_log = QTextEdit()
        self.raw_log.setMaximumHeight(150)
        self.raw_log.setFont(QFont("Monospace", 8))
        self.raw_log.setReadOnly(True)
        self.layout.addWidget(QLabel("Raw Data Log:"))
        self.layout.addWidget(self.raw_log)
    
    def update_live_data(self, data: dict):
        """Update live data display"""
        # This is a simplified parser - actual implementation would depend on
        # the specific LOG_ENTRY_SIZE and TS ini configuration
        raw = data.get('raw', b'')
        if raw:
            # Log raw data
            hex_str = ' '.join(f'{b:02X}' for b in raw[:64])
            self.raw_log.append(f"[{time.strftime('%H:%M:%S')}] {hex_str}...")
            # Keep only last 100 lines
            while self.raw_log.document().blockCount() > 100:
                cursor = self.raw_log.textCursor()
                cursor.movePosition(cursor.MoveOperation.Start)
                cursor.select(cursor.SelectionType.BlockUnderCursor)
                cursor.removeSelectedText()


class ConnectionWidget(QWidget):
    """Widget for serial connection management"""
    
    # Signals must be class attributes in PyQt6
    connection_changed = pyqtSignal(bool)
    config_changed = pyqtSignal(dict)
    single_shot_requested = pyqtSignal()
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.layout = QVBoxLayout(self)
        
        # Port selection
        port_group = QGroupBox("Connection")
        port_layout = QGridLayout(port_group)
        
        port_layout.addWidget(QLabel("Port:"), 0, 0)
        self.port_combo = QComboBox()
        self.refresh_ports()
        port_layout.addWidget(self.port_combo, 0, 1)
        
        self.refresh_btn = QPushButton("Refresh")
        self.refresh_btn.clicked.connect(self.refresh_ports)
        port_layout.addWidget(self.refresh_btn, 0, 2)
        
        port_layout.addWidget(QLabel("Baudrate:"), 1, 0)
        self.baud_combo = QComboBox()
        self.baud_combo.addItems(['9600', '19200', '38400', '57600', '115200', '230400', '460800', '921600'])
        self.baud_combo.setCurrentText('115200')
        port_layout.addWidget(self.baud_combo, 1, 1)
        
        self.connect_btn = QPushButton("Connect")
        self.connect_btn.setCheckable(True)
        self.connect_btn.clicked.connect(self.toggle_connection)
        port_layout.addWidget(self.connect_btn, 2, 0, 1, 3)
        
        self.status_label = QLabel("Disconnected")
        self.status_label.setStyleSheet("color: red; font-weight: bold;")
        port_layout.addWidget(self.status_label, 3, 0, 1, 3)
        
        self.layout.addWidget(port_group)
        
        # Trigger configuration
        trigger_group = QGroupBox("Trigger Wheel Configuration")
        trigger_layout = QGridLayout(trigger_group)
        
        trigger_layout.addWidget(QLabel("Total Teeth:"), 0, 0)
        self.teeth_spin = QSpinBox()
        self.teeth_spin.setRange(2, 100)
        self.teeth_spin.setValue(36)
        trigger_layout.addWidget(self.teeth_spin, 0, 1)
        
        trigger_layout.addWidget(QLabel("Missing Teeth:"), 1, 0)
        self.missing_spin = QSpinBox()
        self.missing_spin.setRange(0, 20)
        self.missing_spin.setValue(2)
        trigger_layout.addWidget(self.missing_spin, 1, 1)
        
        self.composite_check = QCheckBox("Composite Logger (Dual Trigger)")
        self.composite_check.setToolTip("Enable for dual trigger patterns (e.g., 36-2 + cam)")
        trigger_layout.addWidget(self.composite_check, 2, 0, 1, 2)
        
        self.layout.addWidget(trigger_group)
        
        # Polling control
        poll_group = QGroupBox("Auto Polling")
        poll_layout = QGridLayout(poll_group)
        
        self.auto_poll_check = QCheckBox("Enable Auto Polling")
        poll_layout.addWidget(self.auto_poll_check, 0, 0, 1, 2)
        
        poll_layout.addWidget(QLabel("Interval (ms):"), 1, 0)
        self.poll_interval = QSpinBox()
        self.poll_interval.setRange(50, 5000)
        self.poll_interval.setValue(200)
        self.poll_interval.setSingleStep(50)
        poll_layout.addWidget(self.poll_interval, 1, 1)
        
        self.single_shot_btn = QPushButton("Single Capture")
        self.single_shot_btn.setEnabled(False)
        poll_layout.addWidget(self.single_shot_btn, 2, 0, 1, 2)
        
        self.layout.addWidget(poll_group)
        
        # Connect internal signals
        self.auto_poll_check.toggled.connect(self._on_auto_poll_toggled)
        self.poll_interval.valueChanged.connect(self._on_config_changed)
        self.teeth_spin.valueChanged.connect(self._on_config_changed)
        self.missing_spin.valueChanged.connect(self._on_config_changed)
        self.composite_check.toggled.connect(self._on_config_changed)
        self.single_shot_btn.clicked.connect(self.single_shot_requested.emit)
    
    def refresh_ports(self):
        """Refresh available serial ports"""
        self.port_combo.clear()
        ports = serial.tools.list_ports.comports()
        for port in ports:
            self.port_combo.addItem(f"{port.device} - {port.description}", port.device)
    
    def toggle_connection(self, checked: bool):
        """Handle connect/disconnect button"""
        if checked:
            self.connect_btn.setText("Disconnect")
            self.connect_btn.setStyleSheet("background-color: #ff4444; color: white;")
            port = self.port_combo.currentData()
            baud = int(self.baud_combo.currentText())
            self.connection_changed.emit(True)
            # Actual connection handled by main window
        else:
            self.connect_btn.setText("Connect")
            self.connect_btn.setStyleSheet("")
            self.status_label.setText("Disconnected")
            self.status_label.setStyleSheet("color: red; font-weight: bold;")
            self.single_shot_btn.setEnabled(False)
            self.connection_changed.emit(False)
    
    def set_connected(self, connected: bool, message: str = ""):
        """Update connection status from worker"""
        if connected:
            self.connect_btn.setChecked(True)
            self.connect_btn.setText("Disconnect")
            self.connect_btn.setStyleSheet("background-color: #ff4444; color: white;")
            self.status_label.setText(f"Connected: {message}")
            self.status_label.setStyleSheet("color: green; font-weight: bold;")
            self.single_shot_btn.setEnabled(True)
        else:
            self.connect_btn.setChecked(False)
            self.connect_btn.setText("Connect")
            self.connect_btn.setStyleSheet("")
            self.status_label.setText(message or "Disconnected")
            self.status_label.setStyleSheet("color: red; font-weight: bold;")
            self.single_shot_btn.setEnabled(False)
    
    def get_config(self) -> dict:
        """Get current configuration"""
        return {
            'port': self.port_combo.currentData(),
            'baudrate': int(self.baud_combo.currentText()),
            'trigger_teeth': self.teeth_spin.value(),
            'missing_teeth': self.missing_spin.value(),
            'composite_mode': self.composite_check.isChecked(),
            'auto_poll': self.auto_poll_check.isChecked(),
            'poll_interval': self.poll_interval.value(),
        }
    
    def _on_auto_poll_toggled(self, checked: bool):
        self._on_config_changed()
    
    def _on_config_changed(self):
        self.config_changed.emit(self.get_config())


class LogWidget(QWidget):
    """Widget for application log messages"""
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.layout = QVBoxLayout(self)
        
        self.log_text = QTextEdit()
        self.log_text.setReadOnly(True)
        self.log_text.setFont(QFont("Monospace", 9))
        self.layout.addWidget(self.log_text)
        
        # Clear button
        clear_btn = QPushButton("Clear Log")
        clear_btn.clicked.connect(self.log_text.clear)
        self.layout.addWidget(clear_btn)
    
    def append_log(self, message: str):
        """Add a log message"""
        timestamp = time.strftime('%H:%M:%S')
        self.log_text.append(f"[{timestamp}] {message}")
        # Auto-scroll
        cursor = self.log_text.textCursor()
        cursor.movePosition(cursor.MoveOperation.End)
        self.log_text.setTextCursor(cursor)


class MainWindow(QMainWindow):
    """Main application window"""
    
    def __init__(self):
        super().__init__()
        self.setWindowTitle("Speeduino Diagnostics & High-Speed Logger")
        self.setMinimumSize(1200, 800)
        
        # Worker thread
        self.worker_thread = QThread()
        self.worker = SerialWorker()
        self.worker.moveToThread(self.worker_thread)
        
        # Connect worker signals
        self.worker.tooth_log_received.connect(self.on_tooth_log_received)
        self.worker.live_data_received.connect(self.on_live_data_received)
        self.worker.connection_status.connect(self.on_connection_status)
        self.worker.error_occurred.connect(self.on_error)
        self.worker.log_message.connect(self.on_log_message)
        
        self.worker_thread.start()
        
        # Setup UI
        self.setup_ui()
        
        # Polling timer for live data
        self.live_data_timer = QTimer()
        self.live_data_timer.timeout.connect(self.request_live_data)
        self.live_data_timer.setInterval(100)  # 10 Hz
        
        # Status bar
        self.status_bar = QStatusBar()
        self.setStatusBar(self.status_bar)
        self.status_bar.showMessage("Ready")
        
        # Progress bar for operations
        self.progress_bar = QProgressBar()
        self.progress_bar.setMaximumWidth(200)
        self.progress_bar.setVisible(False)
        self.status_bar.addPermanentWidget(self.progress_bar)
    
    def setup_ui(self):
        """Setup the main UI layout"""
        central = QWidget()
        self.setCentralWidget(central)
        main_layout = QHBoxLayout(central)
        
        # Left panel - Connection & Controls
        left_panel = QWidget()
        left_layout = QVBoxLayout(left_panel)
        left_panel.setMaximumWidth(350)
        
        self.connection_widget = ConnectionWidget()
        self.connection_widget.connection_changed.connect(self.on_connection_request)
        self.connection_widget.config_changed.connect(self.on_config_changed)
        self.connection_widget.single_shot_requested.connect(self.request_tooth_log)
        left_layout.addWidget(self.connection_widget)
        
        # Log widget
        self.log_widget = LogWidget()
        left_layout.addWidget(self.log_widget)
        
        main_layout.addWidget(left_panel)
        
        # Right panel - Visualization tabs
        self.tabs = QTabWidget()
        
        # RPM Waveform tab
        self.rpm_widget = RPMWaveformWidget()
        self.tabs.addTab(self.rpm_widget, "RPM Waveform")
        
        # Tooth Intervals tab
        self.interval_widget = QWidget()
        interval_layout = QVBoxLayout(self.interval_widget)
        # The interval plot is already in rpm_widget, add another view here if needed
        interval_layout.addWidget(QLabel("Tooth intervals are shown in the RPM Waveform tab"))
        self.tabs.addTab(self.interval_widget, "Tooth Intervals")
        
        # Composite Logger tab
        self.composite_widget = QWidget()
        composite_layout = QVBoxLayout(self.composite_widget)
        composite_layout.addWidget(QLabel("Composite trigger status shown in RPM Waveform tab"))
        self.tabs.addTab(self.composite_widget, "Composite Logger")
        
        # Live Data tab
        self.live_data_widget = LiveDataWidget()
        self.tabs.addTab(self.live_data_widget, "Live Data")
        
        main_layout.addWidget(self.tabs, 1)
        
        # Apply dark theme
        self.apply_theme()
    
    def apply_theme(self):
        """Apply a nice theme"""
        self.setStyleSheet("""
            QMainWindow { background-color: #f5f5f5; }
            QGroupBox { 
                font-weight: bold; 
                border: 1px solid #ccc; 
                border-radius: 4px; 
                margin-top: 8px; 
                padding-top: 8px;
            }
            QGroupBox::title { 
                subcontrol-origin: margin; 
                left: 8px; 
                padding: 0 4px; 
            }
            QPushButton { 
                padding: 6px 12px; 
                border-radius: 4px; 
                background-color: #e0e0e0; 
                border: 1px solid #aaa;
            }
            QPushButton:hover { background-color: #d0d0d0; }
            QPushButton:pressed { background-color: #c0c0c0; }
            QPushButton:checked { background-color: #ff4444; color: white; }
            QComboBox, QSpinBox, QDoubleSpinBox { 
                padding: 4px; 
                border: 1px solid #aaa; 
                border-radius: 3px; 
            }
            QTextEdit { 
                border: 1px solid #aaa; 
                border-radius: 3px; 
                background-color: white;
            }
            QTabWidget::pane { 
                border: 1px solid #aaa; 
                border-radius: 3px; 
            }
            QTabBar::tab { 
                padding: 8px 16px; 
                margin-right: 2px; 
            }
            QTabBar::tab:selected { 
                background-color: #e0e0e0; 
                border-bottom: 2px solid #1f77b4; 
            }
        """)
    
    def on_connection_request(self, connect: bool):
        """Handle connection request from UI"""
        if connect:
            config = self.connection_widget.get_config()
            self.progress_bar.setVisible(True)
            self.progress_bar.setRange(0, 0)  # Indeterminate
            # Run connection in worker thread
            QTimer.singleShot(0, lambda: self.worker.connect(config['port'], config['baudrate']))
        else:
            self.worker.disconnect()
            self.live_data_timer.stop()
            self.progress_bar.setVisible(False)
    
    def on_connection_status(self, connected: bool, message: str):
        """Handle connection status from worker"""
        self.connection_widget.set_connected(connected, message)
        self.progress_bar.setVisible(False)
        if connected:
            self.live_data_timer.start()
            self.status_bar.showMessage(message)
        else:
            self.live_data_timer.stop()
            self.status_bar.showMessage(message)
    
    def on_config_changed(self, config: dict):
        """Handle configuration changes"""
        self.worker.set_trigger_config(config['trigger_teeth'], config['missing_teeth'])
        self.worker.set_composite_mode(config['composite_mode'])
        self.worker.set_polling(config['auto_poll'], config['poll_interval'])
        
        if config['auto_poll'] and self.worker.protocol:
            # Polling is handled in worker thread
            pass
    
    def request_tooth_log(self):
        """Request a single tooth log capture"""
        self.progress_bar.setVisible(True)
        self.progress_bar.setRange(0, 0)
        self.status_bar.showMessage("Capturing tooth log...")
        QTimer.singleShot(0, self.worker.request_tooth_log)
    
    def request_live_data(self):
        """Request live data from ECU"""
        if self.worker.protocol:
            self.worker.request_live_data()
    
    def on_tooth_log_received(self, data: ToothLogData):
        """Handle received tooth log data"""
        self.rpm_widget.update_data(data)
        self.progress_bar.setVisible(False)
        self.status_bar.showMessage(f"Tooth log captured: {len(data.intervals)} teeth, Avg RPM: {np.mean(data.rpm_values):.0f}" if data.rpm_values else "Tooth log captured")
        self.log_widget.append_log(f"Tooth log: {len(data.intervals)} intervals, RPM range: {min(data.rpm_values):.0f}-{max(data.rpm_values):.0f}" if data.rpm_values else "Tooth log received (no valid data)")
    
    def on_live_data_received(self, data: dict):
        """Handle received live data"""
        self.live_data_widget.update_live_data(data)
    
    def on_error(self, message: str):
        """Handle error from worker"""
        self.progress_bar.setVisible(False)
        self.status_bar.showMessage(f"Error: {message}")
        self.log_widget.append_log(f"ERROR: {message}")
        QMessageBox.warning(self, "Error", message)
    
    def on_log_message(self, message: str):
        """Handle log message from worker"""
        self.log_widget.append_log(message)
    
    def closeEvent(self, event):
        """Handle window close"""
        self.worker.disconnect()
        self.worker_thread.quit()
        self.worker_thread.wait(3000)
        event.accept()


def main():
    """Main entry point"""
    app = QApplication(sys.argv)
    app.setApplicationName("Speeduino Diagnostics")
    app.setApplicationVersion("1.0.0")
    
    window = MainWindow()
    window.show()
    
    sys.exit(app.exec())


if __name__ == "__main__":
    main()