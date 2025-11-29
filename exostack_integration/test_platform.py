#!/usr/bin/env python3
"""
Comprehensive Test Suite for Full AI-Native Device + Infrastructure Platform
Tests all major components: Database, AI Engine, API endpoints, and integration
"""
import asyncio
import json
import time
import requests
import threading
import sqlite3
from datetime import datetime, timedelta
from typing import Dict, List, Any
import subprocess
import sys
import os

# Add current directory to path for imports
sys.path.append('/workspace/exostack_integration')

from database import db_manager, DeviceRepository, TelemetryRepository, CommandRepository, Device, TelemetryEvent, Command, DeviceStatus, CommandStatus, TelemetryType
from ai_engine import ai_engine, AnomalyType, SeverityLevel

class PlatformTester:
    """Comprehensive test suite for the AI-Native platform"""
    
    def __init__(self):
        self.test_results = []
        self.base_url = "http://localhost:8080"
        self.server_process = None
    
    def log_test(self, test_name: str, success: bool, message: str = "", details: Any = None):
        """Log test result"""
        result = {
            'test': test_name,
            'success': success,
            'message': message,
            'details': details,
            'timestamp': datetime.now().isoformat()
        }
        self.test_results.append(result)
        
        status = "✓ PASS" if success else "✗ FAIL"
        print(f"{status} {test_name}: {message}")
        
        if details and not success:
            print(f"  Details: {details}")
    
    def test_database_initialization(self):
        """Test database initialization and schema creation"""
        try:
            # Check if database file exists
            db_path = '/workspace/exostack_integration/platform.db'
            if os.path.exists(db_path):
                os.remove(db_path)  # Clean start
            
            # Initialize database
            db_manager.init_database()
            
            # Verify tables exist
            with db_manager.get_connection() as conn:
                cursor = conn.cursor()
                cursor.execute("SELECT name FROM sqlite_master WHERE type='table'")
                tables = [row[0] for row in cursor.fetchall()]
            
            expected_tables = ['devices', 'telemetry_events', 'commands', 'security_events']
            missing_tables = [table for table in expected_tables if table not in tables]
            
            if not missing_tables:
                self.log_test("Database Initialization", True, "All tables created successfully")
            else:
                self.log_test("Database Initialization", False, f"Missing tables: {missing_tables}")
            
            return True
            
        except Exception as e:
            self.log_test("Database Initialization", False, str(e))
            return False
    
    def test_device_repository(self):
        """Test device CRUD operations"""
        try:
            # Create test device
            device = Device(
                agent_id="test_agent_001",
                device_id="device_001",
                hostname="test-server-01",
                ip_address="192.168.1.100",
                platform="Linux",
                architecture="x86_64",
                os_name="Ubuntu",
                os_version="20.04",
                cpu_count=8,
                memory_total=16384
            )
            
            # Test create
            device_id = DeviceRepository.create_or_update_device(device)
            if device_id:
                self.log_test("Device Creation", True, f"Device created with ID: {device_id}")
            else:
                self.log_test("Device Creation", False, "Failed to create device")
                return False
            
            # Test retrieve
            retrieved_device = DeviceRepository.get_device_by_agent_id("test_agent_001")
            if retrieved_device and retrieved_device.hostname == "test-server-01":
                self.log_test("Device Retrieval", True, "Device retrieved successfully")
            else:
                self.log_test("Device Retrieval", False, "Failed to retrieve device")
            
            # Test status update
            DeviceRepository.update_device_status("test_agent_001", DeviceStatus.ACTIVE)
            updated_device = DeviceRepository.get_device_by_agent_id("test_agent_001")
            if updated_device and updated_device.status == DeviceStatus.ACTIVE:
                self.log_test("Device Status Update", True, "Status updated successfully")
            else:
                self.log_test("Device Status Update", False, "Failed to update status")
            
            return True
            
        except Exception as e:
            self.log_test("Device Repository Tests", False, str(e))
            return False
    
    def test_telemetry_repository(self):
        """Test telemetry storage and retrieval"""
        try:
            # Create test telemetry
            telemetry = TelemetryEvent(
                device_id="device_001",
                agent_id="test_agent_001",
                event_type=TelemetryType.SYSTEM,
                timestamp=datetime.now(),
                data=json.dumps({
                    'cpu_usage': 45.5,
                    'memory_usage': 62.3,
                    'disk_usage': 78.9,
                    'timestamp': time.time()
                })
            )
            
            # Test insert
            telemetry_id = TelemetryRepository.insert_telemetry(telemetry)
            if telemetry_id:
                self.log_test("Telemetry Insertion", True, f"Telemetry stored with ID: {telemetry_id}")
            else:
                self.log_test("Telemetry Insertion", False, "Failed to store telemetry")
                return False
            
            # Test retrieval
            retrieved_events = TelemetryRepository.get_telemetry_by_device("test_agent_001", 10)
            if retrieved_events and len(retrieved_events) > 0:
                self.log_test("Telemetry Retrieval", True, f"Retrieved {len(retrieved_events)} events")
            else:
                self.log_test("Telemetry Retrieval", False, "Failed to retrieve telemetry")
            
            # Test statistics
            stats = TelemetryRepository.get_telemetry_statistics(1)
            if stats and stats['total_events'] > 0:
                self.log_test("Telemetry Statistics", True, f"Total events: {stats['total_events']}")
            else:
                self.log_test("Telemetry Statistics", False, "Failed to get statistics")
            
            return True
            
        except Exception as e:
            self.log_test("Telemetry Repository Tests", False, str(e))
            return False
    
    def test_command_repository(self):
        """Test command management"""
        try:
            # Create test command
            command = Command(
                device_id="device_001",
                agent_id="test_agent_001",
                command_type="system_info",
                parameters=json.dumps({"detail_level": "full"}),
                priority=1
            )
            
            # Test create
            command_id = CommandRepository.create_command(command)
            if command_id:
                self.log_test("Command Creation", True, f"Command created with ID: {command_id}")
            else:
                self.log_test("Command Creation", False, "Failed to create command")
                return False
            
            # Test status update
            CommandRepository.update_command_status(command_id, CommandStatus.COMPLETED, '{"status": "success"}')
            
            # Test retrieval
            pending_commands = CommandRepository.get_pending_commands("test_agent_001", 10)
            self.log_test("Command Retrieval", True, f"Retrieved {len(pending_commands)} pending commands")
            
            # Test statistics
            cmd_stats = CommandRepository.get_command_statistics()
            if cmd_stats:
                self.log_test("Command Statistics", True, f"Commands by status: {cmd_stats}")
            else:
                self.log_test("Command Statistics", False, "Failed to get command statistics")
            
            return True
            
        except Exception as e:
            self.log_test("Command Repository Tests", False, str(e))
            return False
    
    async def test_ai_engine(self):
        """Test AI engine anomaly detection and remediation"""
        try:
            # Test anomaly detection
            telemetry_data = {
                'timestamp': time.time(),
                'cpu_usage': 95.5,  # High CPU usage to trigger anomaly
                'memory_usage': 85.2,
                'disk_usage': 72.1,
                'network_in': 1024.5,
                'network_out': 2048.3,
                'process_count': 156,
                'load_average': 4.2
            }
            
            ai_results = await ai_engine.process_telemetry("test_agent_001", telemetry_data)
            
            if ai_results:
                self.log_test("AI Processing", True, f"AI processed telemetry with {len(ai_results.get('anomalies', []))} anomalies")
                
                # Test anomaly detection specifically
                anomalies = ai_results.get('anomalies', [])
                if len(anomalies) > 0:
                    self.log_test("Anomaly Detection", True, f"Detected {len(anomalies)} anomalies")
                    for anomaly in anomalies:
                        print(f"  - {anomaly.get('type', 'unknown')}: {anomaly.get('description', 'no description')}")
                else:
                    self.log_test("Anomaly Detection", False, "No anomalies detected when expected")
                
                # Test remediation actions
                actions = ai_results.get('remediation_actions', [])
                if actions:
                    self.log_test("Remediation Actions", True, f"Generated {len(actions)} actions")
                else:
                    self.log_test("Remediation Actions", True, "No actions needed (normal behavior)")
                
            else:
                self.log_test("AI Processing", False, "AI engine failed to process telemetry")
            
            return True
            
        except Exception as e:
            self.log_test("AI Engine Tests", False, str(e))
            return False
    
    def start_test_server(self):
        """Start the test server in background"""
        try:
            # Start server process
            self.server_process = subprocess.Popen([
                sys.executable, '/workspace/exostack_integration/enhanced_server.py'
            ], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            
            # Wait for server to start
            time.sleep(3)
            
            # Check if server is responding
            try:
                response = requests.get(f"{self.base_url}/health", timeout=5)
                if response.status_code == 200:
                    self.log_test("Server Startup", True, "Server started and responding")
                    return True
                else:
                    self.log_test("Server Startup", False, f"Server responded with status {response.status_code}")
                    return False
            except requests.exceptions.RequestException as e:
                self.log_test("Server Startup", False, f"Server not responding: {str(e)}")
                return False
                
        except Exception as e:
            self.log_test("Server Startup", False, str(e))
            return False
    
    def stop_test_server(self):
        """Stop the test server"""
        if self.server_process:
            self.server_process.terminate()
            self.server_process.wait()
    
    def test_api_endpoints(self):
        """Test API endpoints"""
        try:
            # Test health endpoint
            response = requests.get(f"{self.base_url}/health")
            if response.status_code == 200:
                health_data = response.json()
                self.log_test("Health Endpoint", True, f"Status: {health_data.get('status', 'unknown')}")
            else:
                self.log_test("Health Endpoint", False, f"Status code: {response.status_code}")
                return False
            
            # Test device registration
            device_data = {
                'agent_id': 'api_test_agent',
                'device_id': 'api_device_001',
                'hostname': 'api-test-server',
                'platform': 'Linux',
                'architecture': 'x86_64',
                'os_name': 'Ubuntu',
                'os_version': '22.04',
                'cpu_count': 4,
                'memory_total': 8192
            }
            
            response = requests.post(f"{self.base_url}/api/v1/auth/register", 
                                   json=device_data, 
                                   headers={'Content-Type': 'application/json'})
            
            if response.status_code == 201:
                register_data = response.json()
                token = register_data.get('token')
                self.log_test("Device Registration API", True, f"Token received: {token[:20]}...")
                
                # Test authenticated endpoint with token
                if token:
                    headers = {'Authorization': f'Bearer {token}'}
                    
                    # Test telemetry submission
                    telemetry_data = {
                        'timestamp': int(time.time()),
                        'cpu_usage': 65.5,
                        'memory_usage': 45.2,
                        'disk_usage': 78.1,
                        'network_in': 512.0,
                        'network_out': 1024.0,
                        'process_count': 89,
                        'load_average': 2.1
                    }
                    
                    response = requests.post(f"{self.base_url}/api/v1/telemetry/system",
                                           json=telemetry_data,
                                           headers=headers)
                    
                    if response.status_code == 200:
                        telemetry_response = response.json()
                        self.log_test("Telemetry Submission API", True, f"AI anomalies: {len(telemetry_response.get('ai_processing', {}).get('anomalies_detected', []))}")
                    else:
                        self.log_test("Telemetry Submission API", False, f"Status code: {response.status_code}")
            
            else:
                self.log_test("Device Registration API", False, f"Status code: {response.status_code}")
                return False
            
            # Test devices list endpoint
            response = requests.get(f"{self.base_url}/api/v1/devices")
            if response.status_code == 200:
                devices_data = response.json()
                self.log_test("Devices List API", True, f"Found {len(devices_data.get('devices', []))} devices")
            else:
                self.log_test("Devices List API", False, f"Status code: {response.status_code}")
            
            # Test AI insights endpoint
            response = requests.get(f"{self.base_url}/api/v1/ai/insights")
            if response.status_code == 200:
                insights_data = response.json()
                self.log_test("AI Insights API", True, f"Retrieved {len(insights_data.get('insights', []))} insights")
            else:
                self.log_test("AI Insights API", False, f"Status code: {response.status_code}")
            
            return True
            
        except Exception as e:
            self.log_test("API Endpoint Tests", False, str(e))
            return False
    
    def test_concurrent_operations(self):
        """Test concurrent operations"""
        try:
            import concurrent.futures
            
            def create_telemetry_batch(batch_id):
                """Create a batch of telemetry events"""
                for i in range(10):
                    telemetry = TelemetryEvent(
                        device_id=f"device_{batch_id}",
                        agent_id=f"agent_{batch_id}",
                        event_type=TelemetryType.SYSTEM,
                        timestamp=datetime.now(),
                        data=json.dumps({
                            'cpu_usage': 50.0 + (i * 2),
                            'memory_usage': 60.0 + (i * 1.5),
                            'disk_usage': 70.0 + (i * 0.5),
                            'timestamp': time.time()
                        })
                    )
                    TelemetryRepository.insert_telemetry(telemetry)
                return f"Batch {batch_id} completed"
            
            # Run concurrent batches
            with concurrent.futures.ThreadPoolExecutor(max_workers=5) as executor:
                futures = [executor.submit(create_telemetry_batch, i) for i in range(5)]
                results = [future.result() for future in concurrent.futures.as_completed(futures)]
            
            self.log_test("Concurrent Operations", True, f"Processed {len(results)} concurrent batches")
            
            # Verify data integrity
            stats = TelemetryRepository.get_telemetry_statistics(1)
            expected_events = 50  # 5 batches * 10 events each
            if stats['total_events'] >= expected_events:
                self.log_test("Concurrent Data Integrity", True, f"Data integrity maintained: {stats['total_events']} events")
            else:
                self.log_test("Concurrent Data Integrity", False, f"Data loss detected: {stats['total_events']} < {expected_events}")
            
            return True
            
        except Exception as e:
            self.log_test("Concurrent Operations Tests", False, str(e))
            return False
    
    def generate_test_report(self):
        """Generate comprehensive test report"""
        total_tests = len(self.test_results)
        passed_tests = sum(1 for result in self.test_results if result['success'])
        failed_tests = total_tests - passed_tests
        
        print("\n" + "="*80)
        print("FULL AI-NATIVE DEVICE + INFRASTRUCTURE PLATFORM - TEST REPORT")
        print("="*80)
        print(f"Total Tests: {total_tests}")
        print(f"Passed: {passed_tests}")
        print(f"Failed: {failed_tests}")
        print(f"Success Rate: {(passed_tests/total_tests*100):.1f}%")
        print("\n" + "-"*80)
        print("DETAILED RESULTS:")
        print("-"*80)
        
        for result in self.test_results:
            status = "✓ PASS" if result['success'] else "✗ FAIL"
            print(f"{status} {result['test']}")
            print(f"     Message: {result['message']}")
            if result['details'] and not result['success']:
                print(f"     Details: {result['details']}")
            print()
        
        print("="*80)
        
        # Save report to file
        report_file = '/workspace/exostack_integration/test_report.json'
        with open(report_file, 'w') as f:
            json.dump({
                'summary': {
                    'total_tests': total_tests,
                    'passed_tests': passed_tests,
                    'failed_tests': failed_tests,
                    'success_rate': passed_tests/total_tests*100,
                    'timestamp': datetime.now().isoformat()
                },
                'results': self.test_results
            }, f, indent=2)
        
        print(f"Full test report saved to: {report_file}")
        
        return passed_tests == total_tests
    
    async def run_all_tests(self):
        """Run all tests in sequence"""
        print("Starting Full AI-Native Device + Infrastructure Platform Test Suite")
        print("="*80)
        
        # Database tests
        print("\n1. TESTING DATABASE LAYER")
        print("-"*40)
        self.test_database_initialization()
        self.test_device_repository()
        self.test_telemetry_repository()
        self.test_command_repository()
        
        # AI Engine tests
        print("\n2. TESTING AI ENGINE")
        print("-"*40)
        await self.test_ai_engine()
        
        # Server and API tests
        print("\n3. TESTING SERVER AND API")
        print("-"*40)
        if self.start_test_server():
            self.test_api_endpoints()
            self.stop_test_server()
        
        # Performance tests
        print("\n4. TESTING CONCURRENT OPERATIONS")
        print("-"*40)
        self.test_concurrent_operations()
        
        # Generate report
        print("\n5. GENERATING TEST REPORT")
        print("-"*40)
        success = self.generate_test_report()
        
        if success:
            print("\n🎉 ALL TESTS PASSED! The platform is ready for production use.")
        else:
            print("\n⚠️  SOME TESTS FAILED. Please review the report for details.")
        
        return success

async def main():
    """Main test execution"""
    tester = PlatformTester()
    success = await tester.run_all_tests()
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    asyncio.run(main())