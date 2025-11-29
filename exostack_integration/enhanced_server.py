"""
Enhanced Full AI-Native Device + Infrastructure Platform Server
Features persistent database storage, AI-powered anomaly detection, and automated remediation
"""
import os
import json
import time
import logging
import asyncio
from datetime import datetime, timedelta
from typing import Dict, List, Any, Optional
from pathlib import Path

# Import our modules
from database import (
    db_manager, DeviceRepository, TelemetryRepository, CommandRepository,
    Device, TelemetryEvent, Command, DeviceStatus, CommandStatus, TelemetryType
)
from ai_engine import ai_engine, AnomalyType, SeverityLevel

# HTTP server and utilities
import http.server
import socketserver
from urllib.parse import urlparse, parse_qs
import urllib.parse

# JWT and authentication
import jwt
import hashlib
import secrets

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

# Configuration
JWT_SECRET_KEY = os.getenv('JWT_SECRET_KEY', 'exostack-ai-native-secret-key-2025')
JWT_ALGORITHM = 'HS256'
API_PORT = int(os.getenv('API_PORT', '8080'))

# In-memory storage for active sessions and rates
active_sessions = {}
rate_limits = {}

class PlatformStats:
    """Platform statistics tracking"""
    def __init__(self):
        self.start_time = datetime.now()
        self.total_requests = 0
        self.successful_requests = 0
        self.failed_requests = 0
        self.ai_processed_events = 0
        self.anomalies_detected = 0
        self.remediation_actions_executed = 0
    
    def to_dict(self):
        uptime = datetime.now() - self.start_time
        return {
            'status': 'healthy',
            'timestamp': int(time.time()),
            'version': '2.0.0',
            'uptime_seconds': int(uptime.total_seconds()),
            'agents_connected': len(DeviceRepository.get_all_devices()),
            'pending_commands': CommandRepository.get_command_statistics()['pending_commands'],
            'telemetry_events_today': TelemetryRepository.get_telemetry_statistics(1)['total_events'],
            'total_agents': len(DeviceRepository.get_all_devices()),
            'total_telemetry_events': TelemetryRepository.get_telemetry_statistics(7)['total_events'],
            'ai_stats': {
                'processed_events': self.ai_processed_events,
                'anomalies_detected': self.anomalies_detected,
                'remediation_actions_executed': self.remediation_actions_executed
            },
            'request_stats': {
                'total': self.total_requests,
                'successful': self.successful_requests,
                'failed': self.failed_requests
            }
        }

# Global stats
platform_stats = PlatformStats()

def generate_agent_id() -> str:
    """Generate a unique agent ID"""
    return f"agent_{secrets.token_hex(8)}"

def validate_jwt_token(token: str) -> Optional[Dict[str, Any]]:
    """Validate JWT token"""
    try:
        payload = jwt.decode(token, JWT_SECRET_KEY, algorithms=[JWT_ALGORITHM])
        return payload
    except Exception as e:
        logger.warning(f"JWT validation failed: {str(e)}")
        return None

def check_rate_limit(client_ip: str, endpoint: str, limit: int = 100) -> bool:
    """Check rate limiting for client"""
    current_time = int(time.time())
    window_start = current_time - (current_time % 60)  # 1-minute window
    
    key = f"{client_ip}:{endpoint}:{window_start}"
    
    if key not in rate_limits:
        rate_limits[key] = 0
    
    rate_limits[key] += 1
    
    # Clean old entries
    old_keys = [k for k in rate_limits.keys() if k.split(':')[-1] != str(window_start)]
    for old_key in old_keys:
        rate_limits.pop(old_key, None)
    
    return rate_limits[key] <= limit

def create_cors_headers():
    """Create CORS headers for cross-origin requests"""
    return {
        'Access-Control-Allow-Origin': '*',
        'Access-Control-Allow-Methods': 'GET, POST, PUT, DELETE, OPTIONS',
        'Access-Control-Allow-Headers': 'Content-Type, Authorization, X-Requested-With',
        'Access-Control-Max-Age': '86400'
    }

def json_response(data: Dict[str, Any], status_code: int = 200, headers: Dict[str, str] = None):
    """Create JSON response with CORS headers"""
    response_headers = create_cors_headers()
    if headers:
        response_headers.update(headers)
    
    return {
        'status_code': status_code,
        'body': json.dumps(data),
        'headers': response_headers
    }

def error_response(message: str, status_code: int = 400, details: str = ""):
    """Create error response"""
    error_data = {
        'error': message,
        'timestamp': datetime.now().isoformat(),
        'status': 'error'
    }
    if details:
        error_data['details'] = details
    
    return json_response(error_data, status_code)

class PlatformHTTPRequestHandler(http.server.BaseHTTPRequestHandler):
    """Enhanced HTTP request handler with AI integration"""
    
    def do_OPTIONS(self):
        """Handle CORS preflight requests"""
        self.send_response(200)
        headers = create_cors_headers()
        for key, value in headers.items():
            self.send_header(key, value)
        self.end_headers()
    
    def do_GET(self):
        """Handle GET requests"""
        client_ip = self.client_address[0]
        platform_stats.total_requests += 1
        
        try:
            path = urlparse(self.path).path
            
            if path == '/health':
                self.handle_health_check()
            elif path.startswith('/api/v1/devices'):
                self.handle_get_devices()
            elif path.startswith('/api/v1/telemetry/stats'):
                self.handle_telemetry_stats()
            elif path.startswith('/api/v1/commands/stats'):
                self.handle_command_stats()
            elif path.startswith('/api/v1/ai/insights'):
                self.handle_get_ai_insights()
            else:
                self.send_error(404, "Endpoint not found")
                
        except Exception as e:
            logger.error(f"GET request error: {str(e)}")
            platform_stats.failed_requests += 1
            response = error_response("Internal server error", 500)
            self.send_json_response(response)
    
    def do_POST(self):
        """Handle POST requests"""
        client_ip = self.client_address[0]
        platform_stats.total_requests += 1
        
        try:
            path = urlparse(self.path).path
            
            if path == '/api/v1/auth/register':
                self.handle_device_registration()
            elif path.startswith('/api/v1/telemetry/system'):
                self.handle_system_telemetry()
            elif path.startswith('/api/v1/telemetry/process'):
                self.handle_process_telemetry()
            elif path.startswith('/api/v1/security/events'):
                self.handle_security_event()
            elif path.startswith('/api/v1/commands/'):
                self.handle_command_execution()
            elif path.startswith('/api/v1/ai/process'):
                self.handle_ai_process()
            else:
                self.send_error(404, "Endpoint not found")
                
        except Exception as e:
            logger.error(f"POST request error: {str(e)}")
            platform_stats.failed_requests += 1
            response = error_response("Internal server error", 500)
            self.send_json_response(response)
    
    def handle_health_check(self):
        """Handle health check endpoint"""
        stats = platform_stats.to_dict()
        response = json_response(stats)
        self.send_json_response(response)
    
    def handle_device_registration(self):
        """Handle device registration"""
        content_length = int(self.headers['Content-Length'])
        post_data = self.rfile.read(content_length)
        
        try:
            data = json.loads(post_data.decode('utf-8'))
        except json.JSONDecodeError:
            response = error_response("Invalid JSON", 400)
            self.send_json_response(response)
            return
        
        # Validate required fields
        required_fields = ['agent_id', 'device_id', 'hostname', 'platform']
        if not all(field in data for field in required_fields):
            response = error_response("Missing required fields", 400)
            self.send_json_response(response)
            return
        
        # Create or update device
        device = Device(
            agent_id=data['agent_id'],
            device_id=data['device_id'],
            hostname=data['hostname'],
            ip_address=data.get('ip_address', ''),
            platform=data['platform'],
            architecture=data.get('architecture', ''),
            os_name=data.get('os_name', ''),
            os_version=data.get('os_version', ''),
            cpu_count=data.get('cpu_count', 0),
            memory_total=data.get('memory_total', 0),
            last_seen=datetime.now()
        )
        
        try:
            device_id = DeviceRepository.create_or_update_device(device)
            
            # Generate JWT token
            token = jwt.encode({
                "sub": data['agent_id'],
                "agent_id": data['agent_id'],
                "device_id": data['device_id'],
                "iss": "exostack-ai-platform",
                "aud": "exostack-ai-native",
                "exp": datetime.utcnow() + timedelta(days=30),
                "iat": datetime.utcnow(),
                "scope": ["telemetry:send", "commands:receive", "policies:read", "ai:process"]
            }, JWT_SECRET_KEY, algorithm=JWT_ALGORITHM)
            
            response_data = {
                "token": token,
                "agent_id": data['agent_id'],
                "device_id": data['device_id'],
                "status": "registered",
                "timestamp": datetime.now().isoformat(),
                "ai_enabled": True,
                "platform_version": "2.0.0"
            }
            
            response = json_response(response_data, 201)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Device registration error: {str(e)}")
            response = error_response("Failed to register device", 500)
            self.send_json_response(response)
    
    def handle_system_telemetry(self):
        """Handle system telemetry with AI processing"""
        # Verify authentication
        auth_header = self.headers.get('Authorization')
        if not auth_header or not auth_header.startswith('Bearer '):
            response = error_response("Authentication required", 401)
            self.send_json_response(response)
            return
        
        token = auth_header.split(' ')[1]
        payload = validate_jwt_token(token)
        if not payload:
            response = error_response("Invalid token", 401)
            self.send_json_response(response)
            return
        
        agent_id = payload.get('agent_id')
        
        # Parse telemetry data
        content_length = int(self.headers['Content-Length'])
        post_data = self.rfile.read(content_length)
        
        try:
            telemetry_data = json.loads(post_data.decode('utf-8'))
        except json.JSONDecodeError:
            response = error_response("Invalid JSON", 400)
            self.send_json_response(response)
            return
        
        # Validate telemetry structure
        required_fields = ['timestamp', 'cpu_usage', 'memory_usage', 'disk_usage']
        if not all(field in telemetry_data for field in required_fields):
            response = error_response("Missing telemetry fields", 400)
            self.send_json_response(response)
            return
        
        try:
            # Store telemetry in database
            telemetry = TelemetryEvent(
                device_id=payload.get('device_id', ''),
                agent_id=agent_id,
                event_type=TelemetryType.SYSTEM,
                timestamp=datetime.fromtimestamp(telemetry_data['timestamp']),
                data=json.dumps(telemetry_data)
            )
            
            telemetry_id = TelemetryRepository.insert_telemetry(telemetry)
            
            # Process through AI engine
            ai_results = asyncio.run(ai_engine.process_telemetry(agent_id, telemetry_data))
            
            # Update platform statistics
            platform_stats.ai_processed_events += 1
            if ai_results.get('anomalies'):
                platform_stats.anomalies_detected += len(ai_results['anomalies'])
            if ai_results.get('remediation_actions'):
                platform_stats.remediation_actions_executed += len(ai_results['remediation_actions'])
            
            # Create command for any remediation actions if needed
            for action in ai_results.get('remediation_actions', []):
                if action['priority'] <= 1:  # High priority actions
                    command = Command(
                        device_id=payload.get('device_id', ''),
                        agent_id=agent_id,
                        command_type=action['action_type'],
                        parameters=json.dumps(action['parameters']),
                        priority=action['priority']
                    )
                    CommandRepository.create_command(command)
            
            # Update device last seen
            DeviceRepository.update_device_status(agent_id, DeviceStatus.ACTIVE)
            
            response_data = {
                "status": "processed",
                "telemetry_id": telemetry_id,
                "ai_processing": {
                    "anomalies_detected": len(ai_results.get('anomalies', [])),
                    "insights_generated": len(ai_results.get('insights', [])),
                    "remediation_actions": len(ai_results.get('remediation_actions', []))
                },
                "ai_results": ai_results,
                "timestamp": datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"System telemetry processing error: {str(e)}")
            response = error_response("Failed to process telemetry", 500)
            self.send_json_response(response)
    
    def handle_process_telemetry(self):
        """Handle process-specific telemetry"""
        # Similar structure to system telemetry but for process data
        auth_header = self.headers.get('Authorization')
        if not auth_header or not auth_header.startswith('Bearer '):
            response = error_response("Authentication required", 401)
            self.send_json_response(response)
            return
        
        token = auth_header.split(' ')[1]
        payload = validate_jwt_token(token)
        if not payload:
            response = error_response("Invalid token", 401)
            self.send_json_response(response)
            return
        
        content_length = int(self.headers['Content-Length'])
        post_data = self.rfile.read(content_length)
        
        try:
            telemetry_data = json.loads(post_data.decode('utf-8'))
            
            telemetry = TelemetryEvent(
                device_id=payload.get('device_id', ''),
                agent_id=payload.get('agent_id', ''),
                event_type=TelemetryType.PROCESS,
                timestamp=datetime.fromtimestamp(telemetry_data.get('timestamp', time.time())),
                data=json.dumps(telemetry_data)
            )
            
            TelemetryRepository.insert_telemetry(telemetry)
            
            response_data = {
                "status": "processed",
                "timestamp": datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Process telemetry error: {str(e)}")
            response = error_response("Failed to process telemetry", 500)
            self.send_json_response(response)
    
    def handle_security_event(self):
        """Handle security events"""
        auth_header = self.headers.get('Authorization')
        if not auth_header or not auth_header.startswith('Bearer '):
            response = error_response("Authentication required", 401)
            self.send_json_response(response)
            return
        
        token = auth_header.split(' ')[1]
        payload = validate_jwt_token(token)
        if not payload:
            response = error_response("Invalid token", 401)
            self.send_json_response(response)
            return
        
        content_length = int(self.headers['Content-Length'])
        post_data = self.rfile.read(content_length)
        
        try:
            event_data = json.loads(post_data.decode('utf-8'))
            
            # Process security event through AI
            ai_results = asyncio.run(ai_engine.process_telemetry(
                payload.get('agent_id', ''), 
                {'security_event': event_data}
            ))
            
            response_data = {
                "status": "security_event_processed",
                "ai_analysis": ai_results,
                "timestamp": datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Security event error: {str(e)}")
            response = error_response("Failed to process security event", 500)
            self.send_json_response(response)
    
    def handle_command_execution(self):
        """Handle command execution responses"""
        auth_header = self.headers.get('Authorization')
        if not auth_header or not auth_header.startswith('Bearer '):
            response = error_response("Authentication required", 401)
            self.send_json_response(response)
            return
        
        token = auth_header.split(' ')[1]
        payload = validate_jwt_token(token)
        if not payload:
            response = error_response("Invalid token", 401)
            self.send_json_response(response)
            return
        
        content_length = int(self.headers['Content-Length'])
        post_data = self.rfile.read(content_length)
        
        try:
            command_data = json.loads(post_data.decode('utf-8'))
            
            # Update command status
            command_id = command_data.get('command_id')
            status_str = command_data.get('status', 'completed')
            
            try:
                status = CommandStatus(status_str)
            except ValueError:
                status = CommandStatus.COMPLETED
            
            CommandRepository.update_command_status(
                command_id,
                status,
                result=json.dumps(command_data.get('result', {})),
                error_message=command_data.get('error', '')
            )
            
            response_data = {
                "status": "command_updated",
                "command_id": command_id,
                "new_status": status.value,
                "timestamp": datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Command execution error: {str(e)}")
            response = error_response("Failed to update command", 500)
            self.send_json_response(response)
    
    def handle_get_devices(self):
        """Get devices with filtering"""
        try:
            # Get query parameters
            parsed_url = urlparse(self.path)
            query_params = parse_qs(parsed_url.query)
            
            status_filter = query_params.get('status', [None])[0]
            status = DeviceStatus(status_filter) if status_filter else None
            
            devices = DeviceRepository.get_all_devices(status)
            
            devices_data = []
            for device in devices:
                devices_data.append({
                    'agent_id': device.agent_id,
                    'device_id': device.device_id,
                    'hostname': device.hostname,
                    'platform': device.platform,
                    'status': device.status.value,
                    'last_seen': device.last_seen.isoformat() if device.last_seen else None,
                    'cpu_count': device.cpu_count,
                    'memory_total': device.memory_total,
                    'created_at': device.created_at.isoformat() if device.created_at else None
                })
            
            response_data = {
                'devices': devices_data,
                'total': len(devices_data),
                'timestamp': datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Get devices error: {str(e)}")
            response = error_response("Failed to get devices", 500)
            self.send_json_response(response)
    
    def handle_telemetry_stats(self):
        """Get telemetry statistics"""
        try:
            parsed_url = urlparse(self.path)
            query_params = parse_qs(parsed_url.query)
            
            days = int(query_params.get('days', ['1'])[0])
            stats = TelemetryRepository.get_telemetry_statistics(days)
            
            response_data = {
                'statistics': stats,
                'timestamp': datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Telemetry stats error: {str(e)}")
            response = error_response("Failed to get telemetry stats", 500)
            self.send_json_response(response)
    
    def handle_command_stats(self):
        """Get command statistics"""
        try:
            stats = CommandRepository.get_command_statistics()
            
            response_data = {
                'statistics': stats,
                'timestamp': datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"Command stats error: {str(e)}")
            response = error_response("Failed to get command stats", 500)
            self.send_json_response(response)
    
    def handle_get_ai_insights(self):
        """Get AI-generated insights"""
        try:
            # Mock insights for demonstration
            insights = [
                {
                    'type': 'capacity_planning',
                    'title': 'Resource Capacity Alert',
                    'description': 'CPU usage trending upward on 3 devices',
                    'confidence': 0.8,
                    'priority': 2,
                    'timestamp': datetime.now().isoformat()
                },
                {
                    'type': 'performance',
                    'title': 'Performance Optimization',
                    'description': 'Memory optimization opportunities detected',
                    'confidence': 0.75,
                    'priority': 3,
                    'timestamp': datetime.now().isoformat()
                }
            ]
            
            response_data = {
                'insights': insights,
                'total': len(insights),
                'timestamp': datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"AI insights error: {str(e)}")
            response = error_response("Failed to get AI insights", 500)
            self.send_json_response(response)
    
    def handle_ai_process(self):
        """Handle direct AI processing requests"""
        auth_header = self.headers.get('Authorization')
        if not auth_header or not auth_header.startswith('Bearer '):
            response = error_response("Authentication required", 401)
            self.send_json_response(response)
            return
        
        token = auth_header.split(' ')[1]
        payload = validate_jwt_token(token)
        if not payload:
            response = error_response("Invalid token", 401)
            self.send_json_response(response)
            return
        
        content_length = int(self.headers['Content-Length'])
        post_data = self.rfile.read(content_length)
        
        try:
            request_data = json.loads(post_data.decode('utf-8'))
            
            agent_id = payload.get('agent_id', '')
            telemetry_data = request_data.get('telemetry', {})
            
            ai_results = asyncio.run(ai_engine.process_telemetry(agent_id, telemetry_data))
            
            response_data = {
                'ai_results': ai_results,
                'timestamp': datetime.now().isoformat()
            }
            
            response = json_response(response_data)
            platform_stats.successful_requests += 1
            self.send_json_response(response)
            
        except Exception as e:
            logger.error(f"AI processing error: {str(e)}")
            response = error_response("Failed to process AI request", 500)
            self.send_json_response(response)
    
    def send_json_response(self, response):
        """Send JSON response with proper headers"""
        self.send_response(response['status_code'])
        
        # Send headers
        for key, value in response['headers'].items():
            self.send_header(key, value)
        self.send_header('Content-Type', 'application/json')
        self.end_headers()
        
        # Send body
        self.wfile.write(response['body'].encode('utf-8'))
    
    def log_message(self, format, *args):
        """Override to customize logging"""
        logger.info(f"{self.client_address[0]} - {format % args}")

def start_server():
    """Start the enhanced platform server"""
    # Initialize AI engine
    ai_engine.start_engine()
    
    # Create server
    with socketserver.TCPServer(("", API_PORT), PlatformHTTPRequestHandler) as httpd:
        logger.info(f"Full AI-Native Device + Infrastructure Platform Server v2.0.0 started on port {API_PORT}")
        logger.info(f"Database: {DATABASE_PATH}")
        logger.info(f"AI Engine: Enabled")
        logger.info(f"JWT Secret: {'*' * (len(JWT_SECRET_KEY) - 4) + JWT_SECRET_KEY[-4:]}")
        
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            logger.info("Server shutting down...")
        finally:
            ai_engine.stop_engine()

if __name__ == "__main__":
    start_server()