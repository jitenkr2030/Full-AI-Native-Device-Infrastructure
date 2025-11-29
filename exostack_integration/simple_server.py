#!/usr/bin/env python3
"""
ExoStack Integration Server - Simplified Version
Basic REST API for AutoAgent telemetry and commands with minimal dependencies.

Author: MiniMax Agent
Date: 2025-11-29
Version: 1.0.0
"""

import json
import time
import uuid
import hashlib
import hmac
import jwt
from datetime import datetime, timezone
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
import threading
import sqlite3
from collections import defaultdict

# Configuration
JWT_SECRET_KEY = "exostack-integration-secret-key-2025"
JWT_ALGORITHM = "HS256"
JWT_EXPIRATION_HOURS = 24
DATABASE_FILE = "exostack_integration.db"

# In-memory storage (will be replaced by SQLite)
agents = {}
commands = defaultdict(list)
telemetry_data = []

# Request tracking
request_counter = 0

class ExoStackHandler(BaseHTTPRequestHandler):
    def log_message(self, format, *args):
        """Override to add timestamps and request IDs"""
        global request_counter
        request_counter += 1
        print(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] Request #{request_counter} - {format % args}")

    def do_OPTIONS(self):
        """Handle CORS preflight requests"""
        self.send_response(200)
        self.send_header('Access-Control-Allow-Origin', '*')
        self.send_header('Access-Control-Allow-Methods', 'GET, POST, PUT, DELETE, OPTIONS')
        self.send_header('Access-Control-Allow-Headers', 'Content-Type, Authorization')
        self.end_headers()

    def send_json_response(self, status_code, data):
        """Send JSON response with CORS headers"""
        self.send_response(status_code)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Access-Control-Allow-Origin', '*')
        self.end_headers()
        self.wfile.write(json.dumps(data).encode())

    def verify_token(self):
        """Verify JWT token from Authorization header"""
        auth_header = self.headers.get('Authorization')
        if not auth_header or not auth_header.startswith('Bearer '):
            return None
        
        try:
            token = auth_header[7:]  # Remove "Bearer " prefix
            payload = jwt.decode(token, JWT_SECRET_KEY, algorithms=[JWT_ALGORITHM], audience=["exostack-hub", "exostack-integration"])
            return payload
        except jwt.ExpiredSignatureError:
            self.send_json_response(401, {"error": "Token expired"})
            return None
        except jwt.InvalidAudienceError:
            self.send_json_response(401, {"error": "Invalid audience"})
            return None
        except jwt.PyJWTError:
            self.send_json_response(401, {"error": "Invalid token"})
            return None

    def do_POST(self):
        """Handle POST requests"""
        path = urlparse(self.path).path
        
        if path == f"/api/{self.server.api_version}/auth/register":
            self.handle_register_device()
        elif path.startswith("/api/"):
            # Check authentication for other endpoints
            token_data = self.verify_token()
            if not token_data:
                return
            
            if "/telemetry/" in path:
                if path.endswith("/system"):
                    self.handle_send_system_telemetry(token_data)
                elif path.endswith("/security"):
                    self.handle_send_security_events(token_data)
                elif path.endswith("/commands") and "/ack" not in path:
                    self.handle_create_command(token_data)
            elif "/commands/" in path and "/ack" in path:
                self.handle_acknowledge_command(token_data)
            elif "/ai/" in path and "/analyze" in path:
                self.handle_ai_analysis(token_data)
            else:
                self.send_json_response(404, {"error": "Endpoint not found"})
        else:
            self.send_json_response(404, {"error": "Endpoint not found"})

    def do_GET(self):
        """Handle GET requests"""
        path = urlparse(self.path).path
        
        # Check authentication for most endpoints
        token_data = self.verify_token()
        if not token_data:
            return
        
        if path == f"/api/{self.server.api_version}/health":
            self.handle_health_check()
        elif "/commands/" in path and not "/ack" in path:
            # Get commands for agent
            agent_id = path.split("/")[-1]
            self.handle_get_commands(agent_id, token_data)
        elif "/agents" in path:
            self.handle_list_agents(token_data)
        else:
            self.send_json_response(404, {"error": "Endpoint not found"})

    def handle_register_device(self):
        """Register a new AutoAgent device"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(content_length).decode('utf-8')
            data = json.loads(body)
            
            device_info = {
                "device_id": data.get("device_id"),
                "hostname": data.get("hostname"),
                "os_type": data.get("os_type"),
                "os_version": data.get("os_version"),
                "cpu_model": data.get("cpu_model"),
                "memory_total": data.get("memory_total"),
                "disk_total": data.get("disk_total"),
                "agent_version": data.get("agent_version"),
                "security_level": data.get("security_level", "standard"),
                "business_criticality": data.get("business_criticality", "medium"),
                "last_seen": datetime.now(timezone.utc).isoformat(),
                "status": "active"
            }
            
            # Check if agent exists
            if device_info["device_id"] in agents:
                agents[device_info["device_id"]].update(device_info)
            else:
                agents[device_info["device_id"]] = device_info
            
            # Generate JWT token
            payload = {
                "sub": device_info["device_id"],
                "agent_id": device_info["device_id"],
                "device_id": device_info["device_id"],
                "iss": "exostack-integration",
                "aud": "exostack-hub",
                "exp": int(time.time()) + (JWT_EXPIRATION_HOURS * 3600),
                "iat": int(time.time()),
                "scope": ["telemetry:send", "commands:receive", "policies:read"]
            }
            token = jwt.encode(payload, JWT_SECRET_KEY, algorithm=JWT_ALGORITHM)
            
            print(f"Device registered: {device_info['device_id']}")
            self.send_json_response(200, {"token": token, "agent_id": device_info["device_id"]})
            
        except Exception as e:
            print(f"Registration error: {e}")
            self.send_json_response(500, {"error": "Registration failed"})

    def handle_send_system_telemetry(self, token_data):
        """Handle system telemetry data"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(content_length).decode('utf-8')
            data = json.loads(body)
            
            # Verify agent ID matches token
            if data["agent_id"] != token_data.get("agent_id"):
                self.send_json_response(403, {"error": "Agent ID mismatch"})
                return
            
            # Store telemetry data
            telemetry_data.append({
                "agent_id": data["agent_id"],
                "timestamp": data["timestamp"],
                "data": data,
                "received_at": time.time()
            })
            
            print(f"Telemetry received from {data['agent_id']}")
            self.send_json_response(200, {"success": True, "message": "Telemetry received"})
            
        except Exception as e:
            print(f"Telemetry error: {e}")
            self.send_json_response(500, {"error": "Failed to process telemetry"})

    def handle_send_security_events(self, token_data):
        """Handle security events"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(content_length).decode('utf-8')
            data = json.loads(body)
            
            # Verify agent ID matches token
            if data["agent_id"] != token_data.get("agent_id"):
                self.send_json_response(403, {"error": "Agent ID mismatch"})
                return
            
            # Process security events
            event_count = len(data.get("events", []))
            print(f"Security events from {data['agent_id']}: {event_count} events")
            
            self.send_json_response(200, {"success": True, "events_processed": event_count})
            
        except Exception as e:
            print(f"Security events error: {e}")
            self.send_json_response(500, {"error": "Failed to process security events"})

    def handle_get_commands(self, agent_id, token_data):
        """Get pending commands for agent"""
        try:
            # Verify agent ID matches token
            if agent_id != token_data.get("agent_id"):
                self.send_json_response(403, {"error": "Agent ID mismatch"})
                return
            
            # Get pending commands
            pending_commands = commands[agent_id]
            command_responses = []
            
            for cmd in pending_commands[:10]:  # Limit to 10 commands
                if cmd["status"] == "pending":
                    command_responses.append({
                        "command_id": cmd["command_id"],
                        "command_type": cmd["command_type"],
                        "payload": cmd["payload"],
                        "timestamp": cmd["timestamp"],
                        "priority": cmd["priority"],
                        "requires_confirmation": cmd["requires_confirmation"]
                    })
            
            self.send_json_response(200, {"commands": command_responses})
            
        except Exception as e:
            print(f"Get commands error: {e}")
            self.send_json_response(500, {"error": "Failed to get commands"})

    def handle_acknowledge_command(self, token_data):
        """Acknowledge command execution"""
        try:
            command_id = self.path.split("/")[-2]  # Extract command_id from path
            
            content_length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(content_length).decode('utf-8')
            data = json.loads(body)
            
            # Find and update command
            found = False
            for agent_id, cmd_list in commands.items():
                for cmd in cmd_list:
                    if cmd["command_id"] == command_id:
                        cmd["status"] = data.get("status", "completed")
                        cmd["result"] = data.get("result", "")
                        cmd["error_message"] = data.get("error", "")
                        cmd["executed_at"] = time.time()
                        found = True
                        break
                if found:
                    break
            
            print(f"Command acknowledged: {command_id}")
            self.send_json_response(200, {"success": True, "message": "Command acknowledgment received"})
            
        except Exception as e:
            print(f"Acknowledge command error: {e}")
            self.send_json_response(500, {"error": "Failed to acknowledge command"})

    def handle_create_command(self, token_data):
        """Create and send command to agent"""
        try:
            # Verify authorization (admin function)
            if "commands:send" not in token_data.get("scope", []):
                self.send_json_response(403, {"error": "Insufficient permissions"})
                return
            
            content_length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(content_length).decode('utf-8')
            data = json.loads(body)
            
            # Create command
            command = {
                "command_id": str(uuid.uuid4()),
                "agent_id": data.get("agent_id"),
                "command_type": data.get("command_type"),
                "payload": data.get("payload"),
                "status": "pending",
                "timestamp": int(time.time()),
                "priority": data.get("priority", "normal"),
                "timeout_seconds": data.get("timeout_seconds", 300),
                "requires_confirmation": data.get("requires_confirmation", False)
            }
            
            # Add to agent's command queue
            commands[command["agent_id"]].append(command)
            
            print(f"Command created for agent {command['agent_id']}: {command['command_type']}")
            self.send_json_response(200, {"command_id": command["command_id"], "status": "pending"})
            
        except Exception as e:
            print(f"Create command error: {e}")
            self.send_json_response(500, {"error": "Failed to create command"})

    def handle_health_check(self):
        """Handle health check"""
        try:
            # Count active agents (active in last 5 minutes)
            current_time = time.time()
            agents_connected = sum(1 for agent in agents.values() 
                                 if current_time - time.mktime(datetime.fromisoformat(agent["last_seen"]).timetuple()) < 300)
            
            # Count pending commands
            pending_commands = sum(1 for cmd_list in commands.values() 
                                 for cmd in cmd_list if cmd["status"] == "pending")
            
            # Count telemetry events today
            today_start = datetime.now().replace(hour=0, minute=0, second=0, microsecond=0).timestamp()
            telemetry_today = sum(1 for event in telemetry_data 
                                if event["received_at"] >= today_start)
            
            health_data = {
                "status": "healthy",
                "timestamp": int(time.time()),
                "version": "1.0.0",
                "agents_connected": agents_connected,
                "pending_commands": pending_commands,
                "telemetry_events_today": telemetry_today,
                "total_agents": len(agents),
                "total_telemetry_events": len(telemetry_data)
            }
            
            self.send_json_response(200, health_data)
            
        except Exception as e:
            print(f"Health check error: {e}")
            self.send_json_response(500, {"error": "Health check failed"})

    def handle_list_agents(self, token_data):
        """List registered agents"""
        try:
            # Verify authorization
            if "agents:read" not in token_data.get("scope", []):
                self.send_json_response(403, {"error": "Insufficient permissions"})
                return
            
            agent_list = []
            for agent_id, agent in agents.items():
                agent_data = {
                    "agent_id": agent["agent_id"],
                    "device_id": agent["device_id"],
                    "hostname": agent["hostname"],
                    "os_type": agent["os_type"],
                    "os_version": agent["os_version"],
                    "status": agent["status"],
                    "last_seen": agent["last_seen"],
                    "business_criticality": agent["business_criticality"]
                }
                agent_list.append(agent_data)
            
            self.send_json_response(200, {"agents": agent_list})
            
        except Exception as e:
            print(f"List agents error: {e}")
            self.send_json_response(500, {"error": "Failed to list agents"})

    def handle_ai_analysis(self, token_data):
        """Request AI analysis for agent data"""
        try:
            # Verify authorization
            if "analytics:read" not in token_data.get("scope", []):
                self.send_json_response(403, {"error": "Insufficient permissions"})
                return
            
            content_length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(content_length).decode('utf-8')
            data = json.loads(body)
            
            # Mock AI analysis
            analysis_result = {
                "decision_id": str(uuid.uuid4()),
                "analysis_type": data.get("analysis_type"),
                "recommendation": "Based on system metrics analysis, consider investigating high CPU usage patterns.",
                "confidence": 0.85,
                "actions": [
                    {
                        "action_type": "investigate_process",
                        "parameters": {"process_pattern": "high_cpu", "threshold": 80.0}
                    },
                    {
                        "action_type": "optimize_memory",
                        "parameters": {"memory_threshold": 85.0}
                    }
                ],
                "approval_required": True
            }
            
            self.send_json_response(200, analysis_result)
            
        except Exception as e:
            print(f"AI analysis error: {e}")
            self.send_json_response(500, {"error": "AI analysis failed"})

class ExoStackServer(HTTPServer):
    def __init__(self, server_address, RequestHandlerClass):
        super().__init__(server_address, RequestHandlerClass)
        self.api_version = "v1"

def init_database():
    """Initialize SQLite database (placeholder)"""
    try:
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        
        # Create tables if they don't exist
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS agents (
                id TEXT PRIMARY KEY,
                device_id TEXT,
                hostname TEXT,
                os_type TEXT,
                os_version TEXT,
                agent_version TEXT,
                last_seen TEXT,
                status TEXT
            )
        ''')
        
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS telemetry (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                agent_id TEXT,
                timestamp TEXT,
                data TEXT,
                received_at REAL
            )
        ''')
        
        conn.commit()
        conn.close()
        print(f"Database initialized: {DATABASE_FILE}")
        
    except Exception as e:
        print(f"Database initialization error: {e}")

def start_background_tasks():
    """Start background processing tasks"""
    def cleanup_old_data():
        """Clean up old data periodically"""
        while True:
            try:
                current_time = time.time()
                # Remove telemetry data older than 1 hour
                global telemetry_data
                telemetry_data = [event for event in telemetry_data 
                                if current_time - event["received_at"] < 3600]
                
                # Remove old commands (older than 1 day)
                for agent_id in list(commands.keys()):
                    commands[agent_id] = [cmd for cmd in commands[agent_id]
                                        if current_time - cmd["timestamp"] < 86400]
                    
                    # Remove empty command lists
                    if not commands[agent_id]:
                        del commands[agent_id]
                
                print(f"Cleanup completed. Active agents: {len(agents)}")
                time.sleep(300)  # Run every 5 minutes
                
            except Exception as e:
                print(f"Background cleanup error: {e}")
                time.sleep(60)

    # Start background thread
    cleanup_thread = threading.Thread(target=cleanup_old_data, daemon=True)
    cleanup_thread.start()

if __name__ == "__main__":
    print("=== ExoStack Integration Server (Simplified) ===")
    print("Author: MiniMax Agent")
    print("Version: 1.0.0")
    print(f"Starting server...")
    
    # Initialize database
    init_database()
    
    # Start background tasks
    start_background_tasks()
    
    # Start server
    server = ExoStackServer(("0.0.0.0", 8000), ExoStackHandler)
    
    try:
        print(f"Server started on http://0.0.0.0:8000")
        print(f"API version: {server.api_version}")
        print("Press Ctrl+C to stop")
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped by user")
        server.shutdown()
    except Exception as e:
        print(f"Server error: {e}")
        server.shutdown()
