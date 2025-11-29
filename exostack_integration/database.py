"""
Database models and configuration for the Full AI-Native Device + Infrastructure Platform
"""
import os
import sqlite3
from datetime import datetime, timedelta
from typing import Optional, Dict, List, Any
from contextlib import contextmanager
from dataclasses import dataclass
from enum import Enum
import json
import threading
import uuid

# Database configuration
DATABASE_PATH = os.getenv('EXOSTACK_DB_PATH', '/workspace/exostack_integration/platform.db')
DB_LOCK = threading.Lock()

class DeviceStatus(Enum):
    """Device status enumeration"""
    ACTIVE = "active"
    INACTIVE = "inactive"
    MAINTENANCE = "maintenance"
    ERROR = "error"

class CommandStatus(Enum):
    """Command status enumeration"""
    PENDING = "pending"
    EXECUTING = "executing"
    COMPLETED = "completed"
    FAILED = "failed"
    TIMEOUT = "timeout"

class TelemetryType(Enum):
    """Telemetry data type enumeration"""
    SYSTEM = "system"
    PROCESS = "process"
    NETWORK = "network"
    SECURITY = "security"
    APPLICATION = "application"

@dataclass
class Device:
    """Device database model"""
    id: Optional[int] = None
    agent_id: str = ""
    device_id: str = ""
    hostname: str = ""
    ip_address: str = ""
    platform: str = ""
    architecture: str = ""
    os_name: str = ""
    os_version: str = ""
    cpu_count: int = 0
    memory_total: int = 0
    status: DeviceStatus = DeviceStatus.ACTIVE
    last_seen: Optional[datetime] = None
    created_at: Optional[datetime] = None
    updated_at: Optional[datetime] = None
    tags: str = "{}"  # JSON string for tags
    metadata: str = "{}"  # JSON string for additional metadata

@dataclass
class TelemetryEvent:
    """Telemetry event database model"""
    id: Optional[int] = None
    device_id: str = ""
    agent_id: str = ""
    event_type: TelemetryType = TelemetryType.SYSTEM
    timestamp: Optional[datetime] = None
    data: str = ""  # JSON string for telemetry data
    processing_status: str = "pending"

@dataclass
class Command:
    """Command database model"""
    id: Optional[int] = None
    device_id: str = ""
    agent_id: str = ""
    command_type: str = ""
    parameters: str = ""  # JSON string
    priority: int = 0
    status: CommandStatus = CommandStatus.PENDING
    created_at: Optional[datetime] = None
    executed_at: Optional[datetime] = None
    completed_at: Optional[datetime] = None
    result: str = ""  # JSON string for command result
    error_message: str = ""

@dataclass
class SecurityEvent:
    """Security event database model"""
    id: Optional[int] = None
    device_id: str = ""
    agent_id: str = ""
    event_type: str = ""
    severity: str = ""
    description: str = ""
    timestamp: Optional[datetime] = None
    raw_data: str = ""  # JSON string
    resolved: bool = False

class DatabaseManager:
    """Database manager with proper connection handling"""
    
    def __init__(self, db_path: str = DATABASE_PATH):
        self.db_path = db_path
        self.ensure_database_directory()
        self.init_database()
    
    def ensure_database_directory(self):
        """Ensure database directory exists"""
        db_dir = os.path.dirname(self.db_path)
        if db_dir and not os.path.exists(db_dir):
            os.makedirs(db_dir)
    
    def init_database(self):
        """Initialize database schema"""
        with self.get_connection() as conn:
            cursor = conn.cursor()
            
            # Create devices table
            cursor.execute('''
                CREATE TABLE IF NOT EXISTS devices (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    agent_id TEXT UNIQUE NOT NULL,
                    device_id TEXT NOT NULL,
                    hostname TEXT NOT NULL,
                    ip_address TEXT,
                    platform TEXT,
                    architecture TEXT,
                    os_name TEXT,
                    os_version TEXT,
                    cpu_count INTEGER DEFAULT 0,
                    memory_total INTEGER DEFAULT 0,
                    status TEXT DEFAULT 'active',
                    last_seen DATETIME,
                    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                    tags TEXT DEFAULT '{}',
                    metadata TEXT DEFAULT '{}'
                )
            ''')
            
            # Create telemetry_events table
            cursor.execute('''
                CREATE TABLE IF NOT EXISTS telemetry_events (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    device_id TEXT NOT NULL,
                    agent_id TEXT NOT NULL,
                    event_type TEXT NOT NULL,
                    timestamp DATETIME NOT NULL,
                    data TEXT NOT NULL,
                    processing_status TEXT DEFAULT 'pending',
                    FOREIGN KEY (device_id) REFERENCES devices (device_id)
                )
            ''')
            
            # Create commands table
            cursor.execute('''
                CREATE TABLE IF NOT EXISTS commands (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    device_id TEXT NOT NULL,
                    agent_id TEXT NOT NULL,
                    command_type TEXT NOT NULL,
                    parameters TEXT,
                    priority INTEGER DEFAULT 0,
                    status TEXT DEFAULT 'pending',
                    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                    executed_at DATETIME,
                    completed_at DATETIME,
                    result TEXT,
                    error_message TEXT,
                    FOREIGN KEY (device_id) REFERENCES devices (device_id)
                )
            ''')
            
            # Create security_events table
            cursor.execute('''
                CREATE TABLE IF NOT EXISTS security_events (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    device_id TEXT NOT NULL,
                    agent_id TEXT NOT NULL,
                    event_type TEXT NOT NULL,
                    severity TEXT NOT NULL,
                    description TEXT NOT NULL,
                    timestamp DATETIME NOT NULL,
                    raw_data TEXT,
                    resolved BOOLEAN DEFAULT FALSE,
                    FOREIGN KEY (device_id) REFERENCES devices (device_id)
                )
            ''')
            
            # Create indexes for better performance
            cursor.execute('CREATE INDEX IF NOT EXISTS idx_devices_agent_id ON devices (agent_id)')
            cursor.execute('CREATE INDEX IF NOT EXISTS idx_devices_status ON devices (status)')
            cursor.execute('CREATE INDEX IF NOT EXISTS idx_telemetry_device_timestamp ON telemetry_events (device_id, timestamp)')
            cursor.execute('CREATE INDEX IF NOT EXISTS idx_commands_device_status ON commands (device_id, status)')
            cursor.execute('CREATE INDEX IF NOT EXISTS idx_security_device_timestamp ON security_events (device_id, timestamp)')
            
            conn.commit()
    
    @contextmanager
    def get_connection(self):
        """Get database connection with proper context management"""
        conn = sqlite3.connect(self.db_path, check_same_thread=False)
        conn.row_factory = sqlite3.Row
        try:
            yield conn
            conn.commit()
        except Exception as e:
            conn.rollback()
            raise e
        finally:
            conn.close()
    
    @contextmanager
    def transaction(self):
        """Execute code within a database transaction"""
        with self.get_connection() as conn:
            cursor = conn.cursor()
            try:
                yield cursor
                conn.commit()
            except Exception:
                conn.rollback()
                raise

# Global database manager instance
db_manager = DatabaseManager()

class DeviceRepository:
    """Repository for device operations"""
    
    @staticmethod
    def create_or_update_device(device: Device) -> int:
        """Create or update a device"""
        with db_manager.transaction() as cursor:
            # Check if device exists
            cursor.execute('SELECT id FROM devices WHERE agent_id = ?', (device.agent_id,))
            existing = cursor.fetchone()
            
            if existing:
                # Update existing device
                cursor.execute('''
                    UPDATE devices SET
                        device_id = ?, hostname = ?, ip_address = ?, platform = ?,
                        architecture = ?, os_name = ?, os_version = ?, cpu_count = ?,
                        memory_total = ?, status = ?, last_seen = ?, updated_at = ?,
                        tags = ?, metadata = ?
                    WHERE agent_id = ?
                ''', (
                    device.device_id, device.hostname, device.ip_address, device.platform,
                    device.architecture, device.os_name, device.os_version, device.cpu_count,
                    device.memory_total, device.status.value, device.last_seen or datetime.now(),
                    datetime.now(), device.tags, device.metadata, device.agent_id
                ))
                return existing['id']
            else:
                # Create new device
                cursor.execute('''
                    INSERT INTO devices (
                        agent_id, device_id, hostname, ip_address, platform, architecture,
                        os_name, os_version, cpu_count, memory_total, status, last_seen,
                        tags, metadata
                    ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                ''', (
                    device.agent_id, device.device_id, device.hostname, device.ip_address,
                    device.platform, device.architecture, device.os_name, device.os_version,
                    device.cpu_count, device.memory_total, device.status.value,
                    device.last_seen or datetime.now(), device.tags, device.metadata
                ))
                return cursor.lastrowid
    
    @staticmethod
    def get_device_by_agent_id(agent_id: str) -> Optional[Device]:
        """Get device by agent ID"""
        with db_manager.get_connection() as conn:
            cursor = conn.cursor()
            cursor.execute('SELECT * FROM devices WHERE agent_id = ?', (agent_id,))
            row = cursor.fetchone()
            
            if row:
                return Device(
                    id=row['id'],
                    agent_id=row['agent_id'],
                    device_id=row['device_id'],
                    hostname=row['hostname'],
                    ip_address=row['ip_address'],
                    platform=row['platform'],
                    architecture=row['architecture'],
                    os_name=row['os_name'],
                    os_version=row['os_version'],
                    cpu_count=row['cpu_count'],
                    memory_total=row['memory_total'],
                    status=DeviceStatus(row['status']),
                    last_seen=row['last_seen'],
                    created_at=row['created_at'],
                    updated_at=row['updated_at'],
                    tags=row['tags'],
                    metadata=row['metadata']
                )
            return None
    
    @staticmethod
    def get_all_devices(status: Optional[DeviceStatus] = None) -> List[Device]:
        """Get all devices, optionally filtered by status"""
        with db_manager.get_connection() as conn:
            cursor = conn.cursor()
            if status:
                cursor.execute('SELECT * FROM devices WHERE status = ?', (status.value,))
            else:
                cursor.execute('SELECT * FROM devices')
            
            devices = []
            for row in cursor.fetchall():
                devices.append(Device(
                    id=row['id'],
                    agent_id=row['agent_id'],
                    device_id=row['device_id'],
                    hostname=row['hostname'],
                    ip_address=row['ip_address'],
                    platform=row['platform'],
                    architecture=row['architecture'],
                    os_name=row['os_name'],
                    os_version=row['os_version'],
                    cpu_count=row['cpu_count'],
                    memory_total=row['memory_total'],
                    status=DeviceStatus(row['status']),
                    last_seen=row['last_seen'],
                    created_at=row['created_at'],
                    updated_at=row['updated_at'],
                    tags=row['tags'],
                    metadata=row['metadata']
                ))
            return devices
    
    @staticmethod
    def update_device_status(agent_id: str, status: DeviceStatus):
        """Update device status"""
        with db_manager.transaction() as cursor:
            cursor.execute('''
                UPDATE devices 
                SET status = ?, last_seen = ?, updated_at = ?
                WHERE agent_id = ?
            ''', (status.value, datetime.now(), datetime.now(), agent_id))

class TelemetryRepository:
    """Repository for telemetry operations"""
    
    @staticmethod
    def insert_telemetry(telemetry: TelemetryEvent) -> int:
        """Insert telemetry event"""
        with db_manager.transaction() as cursor:
            cursor.execute('''
                INSERT INTO telemetry_events (
                    device_id, agent_id, event_type, timestamp, data, processing_status
                ) VALUES (?, ?, ?, ?, ?, ?)
            ''', (
                telemetry.device_id, telemetry.agent_id, telemetry.event_type.value,
                telemetry.timestamp or datetime.now(), telemetry.data, telemetry.processing_status
            ))
            return cursor.lastrowid
    
    @staticmethod
    def get_telemetry_by_device(agent_id: str, limit: int = 100) -> List[TelemetryEvent]:
        """Get telemetry events for a device"""
        with db_manager.get_connection() as conn:
            cursor = conn.cursor()
            cursor.execute('''
                SELECT * FROM telemetry_events 
                WHERE agent_id = ? 
                ORDER BY timestamp DESC 
                LIMIT ?
            ''', (agent_id, limit))
            
            events = []
            for row in cursor.fetchall():
                events.append(TelemetryEvent(
                    id=row['id'],
                    device_id=row['device_id'],
                    agent_id=row['agent_id'],
                    event_type=TelemetryType(row['event_type']),
                    timestamp=row['timestamp'],
                    data=row['data'],
                    processing_status=row['processing_status']
                ))
            return events
    
    @staticmethod
    def get_telemetry_statistics(days: int = 1) -> Dict[str, Any]:
        """Get telemetry statistics"""
        with db_manager.get_connection() as conn:
            cursor = conn.cursor()
            
            # Total events in the last N days
            cursor.execute('''
                SELECT COUNT(*) as total_events,
                       COUNT(DISTINCT agent_id) as unique_agents
                FROM telemetry_events 
                WHERE timestamp >= ?
            ''', (datetime.now() - timedelta(days=days),))
            
            stats = cursor.fetchone()
            
            # Events by type
            cursor.execute('''
                SELECT event_type, COUNT(*) as count
                FROM telemetry_events 
                WHERE timestamp >= ?
                GROUP BY event_type
            ''', (datetime.now() - timedelta(days=days),))
            
            type_stats = {}
            for row in cursor.fetchall():
                type_stats[row['event_type']] = row['count']
            
            return {
                'total_events': stats['total_events'],
                'unique_agents': stats['unique_agents'],
                'events_by_type': type_stats,
                'period_days': days
            }

class CommandRepository:
    """Repository for command operations"""
    
    @staticmethod
    def create_command(command: Command) -> int:
        """Create a new command"""
        with db_manager.transaction() as cursor:
            cursor.execute('''
                INSERT INTO commands (
                    device_id, agent_id, command_type, parameters, priority, status,
                    result, error_message
                ) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
            ''', (
                command.device_id, command.agent_id, command.command_type,
                command.parameters, command.priority, command.status.value,
                command.result, command.error_message
            ))
            return cursor.lastrowid
    
    @staticmethod
    def get_pending_commands(agent_id: str, limit: int = 10) -> List[Command]:
        """Get pending commands for an agent"""
        with db_manager.get_connection() as conn:
            cursor = conn.cursor()
            cursor.execute('''
                SELECT * FROM commands 
                WHERE agent_id = ? AND status = 'pending'
                ORDER BY priority DESC, created_at ASC
                LIMIT ?
            ''', (agent_id, limit))
            
            commands = []
            for row in cursor.fetchall():
                commands.append(Command(
                    id=row['id'],
                    device_id=row['device_id'],
                    agent_id=row['agent_id'],
                    command_type=row['command_type'],
                    parameters=row['parameters'],
                    priority=row['priority'],
                    status=CommandStatus(row['status']),
                    created_at=row['created_at'],
                    executed_at=row['executed_at'],
                    completed_at=row['completed_at'],
                    result=row['result'],
                    error_message=row['error_message']
                ))
            return commands
    
    @staticmethod
    def update_command_status(command_id: int, status: CommandStatus, 
                            result: str = "", error_message: str = ""):
        """Update command status and result"""
        with db_manager.transaction() as cursor:
            update_fields = ['status = ?']
            params = [status.value]
            
            if status == CommandStatus.EXECUTING:
                update_fields.append('executed_at = ?')
                params.append(datetime.now())
            elif status in [CommandStatus.COMPLETED, CommandStatus.FAILED, CommandStatus.TIMEOUT]:
                update_fields.append('completed_at = ?')
                params.append(datetime.now())
            
            if result:
                update_fields.append('result = ?')
                params.append(result)
            
            if error_message:
                update_fields.append('error_message = ?')
                params.append(error_message)
            
            params.append(command_id)
            
            cursor.execute(f'''
                UPDATE commands 
                SET {', '.join(update_fields)}
                WHERE id = ?
            ''', params)
    
    @staticmethod
    def get_command_statistics() -> Dict[str, Any]:
        """Get command statistics"""
        with db_manager.get_connection() as conn:
            cursor = conn.cursor()
            
            # Total commands by status
            cursor.execute('''
                SELECT status, COUNT(*) as count
                FROM commands 
                GROUP BY status
            ''')
            
            status_stats = {}
            for row in cursor.fetchall():
                status_stats[row['status']] = row['count']
            
            # Pending commands count
            cursor.execute('SELECT COUNT(*) as pending FROM commands WHERE status = ?', ('pending',))
            pending_result = cursor.fetchone()
            pending = pending_result['pending'] if pending_result else 0
            
            return {
                'commands_by_status': status_stats,
                'pending_commands': pending
            }