#!/usr/bin/env python3
"""
Platform Demo Script - Shows AI-Native capabilities
"""
import asyncio
import json
import time
import random
import sys
import os
import requests
from datetime import datetime, timedelta
from concurrent.futures import ThreadPoolExecutor

# Add current directory to path
sys.path.append('/workspace/exostack_integration')

from database import db_manager, DeviceRepository, TelemetryRepository, CommandRepository, Device, TelemetryEvent, DeviceStatus, TelemetryType
from ai_engine import ai_engine

class PlatformDemo:
    """Demonstration of AI-Native Platform capabilities"""
    
    def __init__(self):
        self.base_url = "http://localhost:8080"
        self.devices = [
            {
                'agent_id': 'demo_server_001',
                'device_id': 'prod-web-server-01',
                'hostname': 'web-server-prod',
                'platform': 'Linux',
                'architecture': 'x86_64',
                'os_name': 'Ubuntu',
                'os_version': '22.04'
            },
            {
                'agent_id': 'demo_db_001',
                'device_id': 'prod-database-01',
                'hostname': 'db-server-prod',
                'platform': 'Linux',
                'architecture': 'x86_64',
                'os_name': 'CentOS',
                'os_version': '8'
            },
            {
                'agent_id': 'demo_cache_001',
                'device_id': 'prod-cache-01',
                'hostname': 'cache-server-prod',
                'platform': 'Linux',
                'architecture': 'x86_64',
                'os_name': 'Debian',
                'os_version': '11'
            }
        ]
    
    def setup_database(self):
        """Initialize database with demo devices"""
        print("Setting up database...")
        
        for device_info in self.devices:
            device = Device(
                agent_id=device_info['agent_id'],
                device_id=device_info['device_id'],
                hostname=device_info['hostname'],
                platform=device_info['platform'],
                architecture=device_info['architecture'],
                os_name=device_info['os_name'],
                os_version=device_info['os_version'],
                cpu_count=random.randint(4, 16),
                memory_total=random.randint(8192, 32768),
                status=DeviceStatus.ACTIVE
            )
            DeviceRepository.create_or_update_device(device)
        
        print(f"Created {len(self.devices)} demo devices")
    
    def generate_historical_data(self, days=7):
        """Generate historical telemetry data for trend analysis"""
        print(f"Generating {days} days of historical telemetry data...")
        
        for device in self.devices:
            base_cpu = random.uniform(30, 70)
            base_memory = random.uniform(40, 80)
            
            for day in range(days):
                for hour in range(0, 24, 2):  # Every 2 hours
                    timestamp = datetime.now() - timedelta(days=days-day, hours=hour)
                    
                    # Simulate varying load patterns
                    load_factor = 1.0
                    if 9 <= hour <= 17:  # Business hours
                        load_factor = 1.3
                    elif 22 <= hour or hour <= 6:  # Night time
                        load_factor = 0.7
                    
                    # Add some anomalies occasionally
                    anomaly_chance = random.random()
                    if anomaly_chance < 0.05:  # 5% chance of anomaly
                        cpu_usage = min(98.0, base_cpu * load_factor * random.uniform(1.5, 2.0))
                        memory_usage = min(95.0, base_memory * load_factor * random.uniform(1.2, 1.8))
                    else:
                        cpu_usage = min(90.0, base_cpu * load_factor * random.uniform(0.8, 1.2))
                        memory_usage = min(85.0, base_memory * load_factor * random.uniform(0.9, 1.1))
                    
                    telemetry = TelemetryEvent(
                        device_id=device['device_id'],
                        agent_id=device['agent_id'],
                        event_type=TelemetryType.SYSTEM,
                        timestamp=timestamp,
                        data=json.dumps({
                            'timestamp': timestamp.timestamp(),
                            'cpu_usage': round(cpu_usage, 1),
                            'memory_usage': round(memory_usage, 1),
                            'disk_usage': random.uniform(60, 85),
                            'network_in': random.uniform(100, 1000),
                            'network_out': random.uniform(200, 2000),
                            'process_count': random.randint(80, 200),
                            'load_average': random.uniform(1.0, 4.0)
                        })
                    )
                    TelemetryRepository.insert_telemetry(telemetry)
        
        print("Historical data generation complete")
    
    async def demonstrate_ai_capabilities(self):
        """Demonstrate AI anomaly detection and remediation"""
        print("\n=== AI CAPABILITIES DEMONSTRATION ===")
        
        # Simulate real-time telemetry with anomalies
        test_scenarios = [
            {
                'name': 'CPU Spike Scenario',
                'data': {
                    'timestamp': time.time(),
                    'cpu_usage': 95.5,  # High CPU
                    'memory_usage': 45.2,
                    'disk_usage': 78.1,
                    'network_in': 512.0,
                    'network_out': 1024.0,
                    'process_count': 89,
                    'load_average': 4.2
                }
            },
            {
                'name': 'Memory Leak Scenario',
                'data': {
                    'timestamp': time.time(),
                    'cpu_usage': 65.5,
                    'memory_usage': 92.3,  # High memory
                    'disk_usage': 78.1,
                    'network_in': 512.0,
                    'network_out': 1024.0,
                    'process_count': 89,
                    'load_average': 2.1
                }
            },
            {
                'name': 'Disk Space Low Scenario',
                'data': {
                    'timestamp': time.time(),
                    'cpu_usage': 45.5,
                    'memory_usage': 62.3,
                    'disk_usage': 96.5,  # Very low disk space
                    'network_in': 512.0,
                    'network_out': 1024.0,
                    'process_count': 89,
                    'load_average': 2.1
                }
            }
        ]
        
        for scenario in test_scenarios:
            print(f"\n--- {scenario['name']} ---")
            
            # Process through AI engine
            ai_results = await ai_engine.process_telemetry('demo_server_001', scenario['data'])
            
            print(f"Anomalies detected: {len(ai_results.get('anomalies', []))}")
            for anomaly in ai_results.get('anomalies', []):
                print(f"  - {anomaly.get('type', 'unknown')}: {anomaly.get('description', 'no description')}")
            
            print(f"Insights generated: {len(ai_results.get('insights', []))}")
            print(f"Remediation actions: {len(ai_results.get('remediation_actions', []))}")
            
            if ai_results.get('remediation_actions'):
                for action in ai_results['remediation_actions']:
                    print(f"  - Action: {action.get('action_type', 'unknown')} (Priority: {action.get('priority', 'unknown')})")
    
    def demonstrate_api_endpoints(self):
        """Demonstrate API functionality"""
        print("\n=== API ENDPOINTS DEMONSTRATION ===")
        
        try:
            # Test health endpoint
            response = requests.get(f"{self.base_url}/health", timeout=5)
            if response.status_code == 200:
                health_data = response.json()
                print(f"✓ Health check: {health_data.get('status', 'unknown')}")
                print(f"  - Connected devices: {health_data.get('agents_connected', 0)}")
                print(f"  - Telemetry events: {health_data.get('telemetry_events_today', 0)}")
                print(f"  - AI anomalies detected: {health_data.get('ai_stats', {}).get('anomalies_detected', 0)}")
            else:
                print(f"✗ Health check failed: {response.status_code}")
            
            # Test devices endpoint
            response = requests.get(f"{self.base_url}/api/v1/devices", timeout=5)
            if response.status_code == 200:
                devices_data = response.json()
                print(f"✓ Devices list: {devices_data.get('total', 0)} devices found")
                for device in devices_data.get('devices', [])[:2]:  # Show first 2
                    print(f"  - {device.get('hostname', 'unknown')} ({device.get('status', 'unknown')})")
            else:
                print(f"✗ Devices endpoint failed: {response.status_code}")
            
            # Test AI insights endpoint
            response = requests.get(f"{self.base_url}/api/v1/ai/insights", timeout=5)
            if response.status_code == 200:
                insights_data = response.json()
                print(f"✓ AI insights: {insights_data.get('total', 0)} insights available")
            else:
                print(f"✗ AI insights endpoint failed: {response.status_code}")
                
        except requests.exceptions.RequestException as e:
            print(f"✗ API demonstration failed: {str(e)}")
    
    def show_database_stats(self):
        """Show database statistics"""
        print("\n=== DATABASE STATISTICS ===")
        
        # Device stats
        devices = DeviceRepository.get_all_devices()
        print(f"Total devices: {len(devices)}")
        
        # Telemetry stats
        telemetry_stats = TelemetryRepository.get_telemetry_statistics(7)
        print(f"Total telemetry events (7 days): {telemetry_stats['total_events']}")
        print(f"Unique agents: {telemetry_stats['unique_agents']}")
        print(f"Events by type:")
        for event_type, count in telemetry_stats['events_by_type'].items():
            print(f"  - {event_type}: {count}")
        
        # Command stats
        cmd_stats = CommandRepository.get_command_statistics()
        print(f"Command statistics:")
        print(f"  - Commands by status: {cmd_stats['commands_by_status']}")
        print(f"  - Pending commands: {cmd_stats['pending_commands']}")
    
    async def run_demo(self):
        """Run the complete demonstration"""
        print("🤖 AI-NATIVE DEVICE + INFRASTRUCTURE PLATFORM DEMO")
        print("=" * 60)
        
        # Setup
        self.setup_database()
        self.generate_historical_data()
        
        # Show database stats
        self.show_database_stats()
        
        # Demonstrate AI capabilities
        await self.demonstrate_ai_capabilities()
        
        # Demonstrate API
        self.demonstrate_api_endpoints()
        
        print("\n" + "=" * 60)
        print("🎉 DEMO COMPLETE!")
        print("\nAccess the web dashboard: http://localhost:8080/dashboard.html")
        print("Platform is ready for real-world deployment! 🚀")

if __name__ == "__main__":
    demo = PlatformDemo()
    asyncio.run(demo.run_demo())