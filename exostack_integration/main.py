#!/usr/bin/env python3
"""
ExoStack Integration Server - Telemetry Collection & Command Distribution
Provides REST API for AutoAgent telemetry ingestion and command distribution.

Author: MiniMax Agent
Date: 2025-11-29
"""

import asyncio
import json
import uuid
import logging
from datetime import datetime, timezone
from typing import List, Dict, Any, Optional
from contextlib import asynccontextmanager
import jwt
import hashlib
import hmac
from dataclasses import dataclass
from pathlib import Path

from fastapi import FastAPI, HTTPException, Depends, Request, BackgroundTasks
from fastapi.middleware.cors import CORSMiddleware
from fastapi.security import HTTPBearer, HTTPAuthorizationCredentials
from pydantic import BaseModel, Field
from sqlalchemy import create_engine, Column, String, DateTime, Text, Float, Boolean, Integer, Index
from sqlalchemy.ext.declarative import declarative_base
from sqlalchemy.orm import sessionmaker, Session
from sqlalchemy.dialects.postgresql import JSONB
import uvicorn

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

# Database Configuration
DATABASE_URL = "sqlite:///./exostack_integration.db"
engine = create_engine(DATABASE_URL, echo=False)
SessionLocal = sessionmaker(autocommit=False, autoflush=False, bind=engine)
Base = declarative_base()

# Security Configuration
JWT_SECRET_KEY = "exostack-integration-secret-key-2025"
JWT_ALGORITHM = "HS256"
JWT_EXPIRATION_HOURS = 24

# Initialize FastAPI
@asynccontextmanager
async def lifespan(app: FastAPI):
    # Startup
    logger.info("Starting ExoStack Integration Server...")
    create_tables()
    await start_background_services()
    logger.info("ExoStack Integration Server started successfully")
    
    yield
    
    # Shutdown
    logger.info("Shutting down ExoStack Integration Server...")
    await stop_background_services()

app = FastAPI(
    title="ExoStack Integration API",
    description="AutoAgent + ExoStack Integration Platform",
    version="1.0.0",
    lifespan=lifespan
)

# CORS Configuration
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],  # Configure appropriately for production
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Security
security = HTTPBearer(auto_error=False)

# Database Models
class AgentDevice(Base):
    __tablename__ = "agent_devices"
    
    id = Column(String, primary_key=True, default=str(uuid.uuid4()))
    agent_id = Column(String, unique=True, nullable=False, index=True)
    device_id = Column(String, nullable=False, index=True)
    hostname = Column(String, nullable=False)
    os_type = Column(String, nullable=False)
    os_version = Column(String, nullable=False)
    cpu_model = Column(String)
    memory_total = Column(Integer)
    disk_total = Column(Integer)
    agent_version = Column(String)
    last_seen = Column(DateTime, default=datetime.now(timezone.utc))
    status = Column(String, default="active")
    security_level = Column(String, default="standard")
    business_criticality = Column(String, default="medium")
    compliance_status = Column(String, default="unknown")
    created_at = Column(DateTime, default=datetime.now(timezone.utc))
    updated_at = Column(DateTime, default=datetime.now(timezone.utc))
    
    # Indexes for performance
    __table_args__ = (
        Index('idx_agent_status', 'status'),
        Index('idx_last_seen', 'last_seen'),
        Index('idx_business_criticality', 'business_criticality'),
    )

class SystemTelemetry(Base):
    __tablename__ = "system_telemetry"
    
    id = Column(String, primary_key=True, default=str(uuid.uuid4()))
    agent_id = Column(String, nullable=False, index=True)
    timestamp = Column(DateTime, nullable=False, index=True)
    cpu_usage_percent = Column(Float)
    memory_usage_percent = Column(Float)
    disk_usage_percent = Column(Float)
    network_bytes_sent = Column(Integer)
    network_bytes_recv = Column(Integer)
    load_average_1min = Column(Float)
    load_average_5min = Column(Float)
    load_average_15min = Column(Float)
    process_count = Column(Integer)
    thread_count = Column(Integer)
    uptime_seconds = Column(Integer)
    raw_data = Column(JSONB)  # Store full telemetry data
    created_at = Column(DateTime, default=datetime.now(timezone.utc))
    
    # Indexes for performance
    __table_args__ = (
        Index('idx_agent_timestamp', 'agent_id', 'timestamp'),
        Index('idx_cpu_high', 'cpu_usage_percent'),
        Index('idx_memory_high', 'memory_usage_percent'),
    )

class SecurityEvent(Base):
    __tablename__ = "security_events"
    
    id = Column(String, primary_key=True, default=str(uuid.uuid4()))
    agent_id = Column(String, nullable=False, index=True)
    event_id = Column(String, nullable=False, index=True)
    event_type = Column(String, nullable=False)
    severity = Column(String, nullable=False)
    description = Column(Text)
    source_ip = Column(String)
    target_process = Column(String)
    file_path = Column(String)
    user = Column(String)
    risk_score = Column(Float)
    false_positive_probability = Column(Float)
    resolved = Column(Boolean, default=False)
    timestamp = Column(DateTime, nullable=False, index=True)
    raw_data = Column(JSONB)  # Store full event data
    created_at = Column(DateTime, default=datetime.now(timezone.utc))
    
    # Indexes for performance
    __table_args__ = (
        Index('idx_agent_timestamp', 'agent_id', 'timestamp'),
        Index('idx_severity', 'severity'),
        Index('idx_unresolved', 'resolved'),
        Index('idx_risk_score', 'risk_score'),
    )

class ProcessInfo(Base):
    __tablename__ = "process_info"
    
    id = Column(String, primary_key=True, default=str(uuid.uuid4()))
    agent_id = Column(String, nullable=False, index=True)
    timestamp = Column(DateTime, nullable=False, index=True)
    pid = Column(Integer, nullable=False)
    name = Column(String, nullable=False)
    command_line = Column(Text)
    user = Column(String)
    cpu_percent = Column(Float)
    memory_percent = Column(Float)
    memory_rss = Column(Integer)  # Resident Set Size in bytes
    memory_vms = Column(Integer)  # Virtual Memory Size in bytes
    status = Column(String)
    connections = Column(JSONB)  # Network connections
    file_handles = Column(Integer)
    start_time = Column(DateTime)
    parent_pid = Column(Integer)
    risk_score = Column(Float)
    created_at = Column(DateTime, default=datetime.now(timezone.utc))
    
    # Indexes for performance
    __table_args__ = (
        Index('idx_agent_timestamp', 'agent_id', 'timestamp'),
        Index('idx_high_cpu', 'cpu_percent'),
        Index('idx_high_memory', 'memory_percent'),
        Index('idx_process_name', 'name'),
    )

class Command(Base):
    __tablename__ = "commands"
    
    id = Column(String, primary_key=True, default=str(uuid.uuid4()))
    command_id = Column(String, nullable=False, unique=True, index=True)
    agent_id = Column(String, nullable=False, index=True)
    command_type = Column(String, nullable=False)
    payload = Column(Text)
    status = Column(String, default="pending", index=True)
    created_at = Column(DateTime, default=datetime.now(timezone.utc))
    updated_at = Column(DateTime, default=datetime.now(timezone.utc), onupdate=datetime.now(timezone.utc))
    executed_at = Column(DateTime)
    result = Column(Text)
    error_message = Column(Text)
    timeout_seconds = Column(Integer, default=300)
    priority = Column(String, default="normal")
    requires_confirmation = Column(Boolean, default=False)
    retry_count = Column(Integer, default=0)
    max_retries = Column(Integer, default=3)
    
    # Indexes for performance
    __table_args__ = (
        Index('idx_agent_status', 'agent_id', 'status'),
        Index('idx_priority', 'priority'),
        Index('idx_created_at', 'created_at'),
    )

class AIDecision(Base):
    __tablename__ = "ai_decisions"
    
    id = Column(String, primary_key=True, default=str(uuid.uuid4()))
    agent_id = Column(String, nullable=False, index=True)
    decision_id = Column(String, nullable=False, unique=True, index=True)
    analysis_type = Column(String, nullable=False)
    recommendation = Column(Text)
    confidence = Column(Float)
    actions = Column(JSONB)  # List of recommended actions
    context = Column(JSONB)  # Analysis context
    triggered_by_event = Column(String)  # Event that triggered this decision
    status = Column(String, default="pending")  # pending, approved, rejected, executed
    approval_required = Column(Boolean, default=True)
    approved_by = Column(String)
    executed_actions = Column(JSONB)
    success = Column(Boolean)
    execution_time_ms = Column(Integer)
    timestamp = Column(DateTime, default=datetime.now(timezone.utc))
    
    # Indexes for performance
    __table_args__ = (
        Index('idx_agent_timestamp', 'agent_id', 'timestamp'),
        Index('idx_analysis_type', 'analysis_type'),
        Index('idx_status', 'status'),
        Index('idx_confidence', 'confidence'),
    )

# Pydantic Models
class DeviceInfo(BaseModel):
    device_id: str
    hostname: str
    os_type: str
    os_version: str
    cpu_model: Optional[str] = None
    memory_total: Optional[int] = None
    disk_total: Optional[int] = None
    agent_version: str
    security_level: Optional[str] = "standard"
    business_criticality: Optional[str] = "medium"

class SystemMetrics(BaseModel):
    cpu_usage_percent: Optional[float] = None
    memory_usage_percent: Optional[float] = None
    disk_usage_percent: Optional[float] = None
    network_bytes_sent: Optional[int] = None
    network_bytes_recv: Optional[int] = None
    load_average_1min: Optional[float] = None
    load_average_5min: Optional[float] = None
    load_average_15min: Optional[float] = None
    process_count: Optional[int] = None
    thread_count: Optional[int] = None
    uptime_seconds: Optional[int] = None

class ProcessData(BaseModel):
    pid: int
    name: str
    command_line: Optional[str] = None
    user: Optional[str] = None
    cpu_percent: Optional[float] = None
    memory_percent: Optional[float] = None
    memory_rss: Optional[int] = None
    memory_vms: Optional[int] = None
    status: Optional[str] = None
    connections: Optional[List[str]] = None
    file_handles: Optional[int] = None
    start_time: Optional[str] = None
    parent_pid: Optional[int] = None
    risk_score: Optional[float] = None

class SecurityEventData(BaseModel):
    event_id: str
    event_type: str
    severity: str
    description: Optional[str] = None
    source_ip: Optional[str] = None
    target_process: Optional[str] = None
    file_path: Optional[str] = None
    user: Optional[str] = None
    risk_score: Optional[float] = None
    false_positive_probability: Optional[float] = None
    metadata: Optional[Dict[str, str]] = None

class TelemetryPayload(BaseModel):
    agent_id: str
    timestamp: int  # Unix timestamp
    system: Optional[SystemMetrics] = None
    processes: Optional[List[ProcessData]] = None
    raw_data: Optional[Dict[str, Any]] = None

class SecurityEventsPayload(BaseModel):
    agent_id: str
    timestamp: int  # Unix timestamp
    events: List[SecurityEventData]

class CommandResponse(BaseModel):
    command_id: str
    command_type: str
    payload: Optional[str] = None
    timestamp: int
    priority: Optional[str] = "normal"
    requires_confirmation: Optional[bool] = False

class CommandAck(BaseModel):
    command_id: str
    status: str
    result: Optional[str] = None
    error: Optional[str] = None
    timestamp: int

class HealthResponse(BaseModel):
    status: str
    timestamp: int
    version: str
    agents_connected: int
    pending_commands: int
    telemetry_events_today: int

class AIAnalysisRequest(BaseModel):
    agent_id: str
    analysis_type: str
    data: Dict[str, Any]
    context: Optional[Dict[str, Any]] = None

# Utility Functions
def create_tables():
    """Create database tables"""
    Base.metadata.create_all(bind=engine)
    logger.info("Database tables created successfully")

def get_db() -> Session:
    """Get database session"""
    db = SessionLocal()
    try:
        yield db
    finally:
        db.close()

def verify_token(credentials: Optional[HTTPAuthorizationCredentials] = Depends(security)) -> Dict[str, Any]:
    """Verify JWT token and return payload"""
    if not credentials:
        raise HTTPException(status_code=401, detail="Authorization token required")
    
    try:
        payload = jwt.decode(credentials.credentials, JWT_SECRET_KEY, algorithms=[JWT_ALGORITHM])
        return payload
    except jwt.ExpiredSignatureError:
        raise HTTPException(status_code=401, detail="Token expired")
    except jwt.JWTError:
        raise HTTPException(status_code=401, detail="Invalid token")

def generate_token(agent_id: str, device_id: str) -> str:
    """Generate JWT token for agent"""
    payload = {
        "sub": agent_id,
        "agent_id": agent_id,
        "device_id": device_id,
        "iss": "exostack-integration",
        "aud": "exostack-hub",
        "exp": datetime.timestamp(datetime.now(timezone.utc)) + (JWT_EXPIRATION_HOURS * 3600),
        "iat": datetime.timestamp(datetime.now(timezone.utc)),
        "scope": ["telemetry:send", "commands:receive", "policies:read"]
    }
    return jwt.encode(payload, JWT_SECRET_KEY, algorithm=JWT_ALGORITHM)

def verify_device_signature(request: Request, device_id: str) -> bool:
    """Verify device signature for security"""
    signature = request.headers.get("X-Device-Signature")
    if not signature:
        return False
    
    # Get request body for signature verification
    body = asyncio.run(request.body())
    expected_signature = hmac.new(
        device_id.encode(),
        body,
        hashlib.sha256
    ).hexdigest()
    
    return hmac.compare_digest(signature, f"sha256={expected_signature}")

# Background Services
async def start_background_services():
    """Start background tasks"""
    logger.info("Starting background services...")
    # Start telemetry processing background task
    asyncio.create_task(process_telemetry_queue())

async def stop_background_services():
    """Stop background tasks"""
    logger.info("Stopping background services...")

# Global variables for background processing
telemetry_queue = asyncio.Queue()
command_queue = asyncio.Queue()

async def process_telemetry_queue():
    """Background task to process telemetry data"""
    while True:
        try:
            telemetry_data = await telemetry_queue.get()
            await process_telemetry_data(telemetry_data)
            telemetry_queue.task_done()
        except Exception as e:
            logger.error(f"Error processing telemetry: {e}")

async def process_telemetry_data(data: Dict[str, Any]):
    """Process individual telemetry data"""
    db = SessionLocal()
    try:
        # Convert timestamp
        timestamp = datetime.fromtimestamp(data["timestamp"], tz=timezone.utc)
        
        # Process system metrics
        if "system" in data and data["system"]:
            system_metrics = SystemTelemetry(
                agent_id=data["agent_id"],
                timestamp=timestamp,
                cpu_usage_percent=data["system"].get("cpu_usage_percent"),
                memory_usage_percent=data["system"].get("memory_usage_percent"),
                disk_usage_percent=data["system"].get("disk_usage_percent"),
                network_bytes_sent=data["system"].get("network_bytes_sent"),
                network_bytes_recv=data["system"].get("network_bytes_recv"),
                load_average_1min=data["system"].get("load_average_1min"),
                load_average_5min=data["system"].get("load_average_5min"),
                load_average_15min=data["system"].get("load_average_15min"),
                process_count=data["system"].get("process_count"),
                thread_count=data["system"].get("thread_count"),
                uptime_seconds=data["system"].get("uptime_seconds"),
                raw_data=data
            )
            db.add(system_metrics)
        
        # Process process information
        if "processes" in data and data["processes"]:
            for proc_data in data["processes"]:
                process_info = ProcessInfo(
                    agent_id=data["agent_id"],
                    timestamp=timestamp,
                    pid=proc_data["pid"],
                    name=proc_data["name"],
                    command_line=proc_data.get("command_line"),
                    user=proc_data.get("user"),
                    cpu_percent=proc_data.get("cpu_percent"),
                    memory_percent=proc_data.get("memory_percent"),
                    memory_rss=proc_data.get("memory_rss"),
                    memory_vms=proc_data.get("memory_vms"),
                    status=proc_data.get("status"),
                    connections=proc_data.get("connections"),
                    file_handles=proc_data.get("file_handles"),
                    start_time=datetime.fromisoformat(proc_data["start_time"].replace("Z", "+00:00")) if proc_data.get("start_time") else None,
                    parent_pid=proc_data.get("parent_pid"),
                    risk_score=proc_data.get("risk_score")
                )
                db.add(process_info)
        
        db.commit()
        logger.info(f"Processed telemetry for agent {data['agent_id']}")
        
    except Exception as e:
        logger.error(f"Error processing telemetry data: {e}")
        db.rollback()
    finally:
        db.close()

# API Endpoints

@app.post("/api/v1/auth/register", response_model=Dict[str, str])
async def register_agent(device_info: DeviceInfo, db: Session = Depends(get_db)):
    """Register new AutoAgent device"""
    try:
        # Check if agent already exists
        existing_agent = db.query(AgentDevice).filter(
            AgentDevice.agent_id == device_info.device_id
        ).first()
        
        if existing_agent:
            # Update existing agent
            existing_agent.hostname = device_info.hostname
            existing_agent.os_type = device_info.os_type
            existing_agent.os_version = device_info.os_version
            existing_agent.cpu_model = device_info.cpu_model
            existing_agent.memory_total = device_info.memory_total
            existing_agent.disk_total = device_info.disk_total
            existing_agent.agent_version = device_info.agent_version
            existing_agent.security_level = device_info.security_level
            existing_agent.business_criticality = device_info.business_criticality
            existing_agent.last_seen = datetime.now(timezone.utc)
            existing_agent.updated_at = datetime.now(timezone.utc)
        else:
            # Create new agent
            agent_device = AgentDevice(
                agent_id=device_info.device_id,
                device_id=device_info.device_id,
                hostname=device_info.hostname,
                os_type=device_info.os_type,
                os_version=device_info.os_version,
                cpu_model=device_info.cpu_model,
                memory_total=device_info.memory_total,
                disk_total=device_info.disk_total,
                agent_version=device_info.agent_version,
                security_level=device_info.security_level,
                business_criticality=device_info.business_criticality
            )
            db.add(agent_device)
        
        db.commit()
        
        # Generate JWT token
        token = generate_token(device_info.device_id, device_info.device_id)
        
        logger.info(f"Agent registered/updated: {device_info.device_id}")
        return {"token": token, "agent_id": device_info.device_id}
        
    except Exception as e:
        logger.error(f"Error registering agent: {e}")
        raise HTTPException(status_code=500, detail="Failed to register agent")

@app.post("/api/v1/telemetry/system")
async def send_system_telemetry(
    payload: TelemetryPayload,
    request: Request,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """Send system telemetry data"""
    try:
        # Verify agent ID matches token
        if payload.agent_id != token_data.get("agent_id"):
            raise HTTPException(status_code=403, detail="Agent ID mismatch")
        
        # Add to telemetry queue for background processing
        telemetry_data = payload.dict()
        telemetry_data["timestamp"] = payload.timestamp
        
        await telemetry_queue.put(telemetry_data)
        
        return {"success": True, "message": "Telemetry received"}
        
    except Exception as e:
        logger.error(f"Error processing telemetry: {e}")
        raise HTTPException(status_code=500, detail="Failed to process telemetry")

@app.post("/api/v1/telemetry/security")
async def send_security_events(
    payload: SecurityEventsPayload,
    request: Request,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """Send security events"""
    try:
        # Verify agent ID matches token
        if payload.agent_id != token_data.get("agent_id"):
            raise HTTPException(status_code=403, detail="Agent ID mismatch")
        
        db = SessionLocal()
        
        # Process security events
        timestamp = datetime.fromtimestamp(payload.timestamp, tz=timezone.utc)
        
        for event_data in payload.events:
            security_event = SecurityEvent(
                agent_id=payload.agent_id,
                event_id=event_data.event_id,
                event_type=event_data.event_type,
                severity=event_data.severity,
                description=event_data.description,
                source_ip=event_data.source_ip,
                target_process=event_data.target_process,
                file_path=event_data.file_path,
                user=event_data.user,
                risk_score=event_data.risk_score,
                false_positive_probability=event_data.false_positive_probability,
                timestamp=timestamp,
                raw_data=event_data.dict()
            )
            db.add(security_event)
        
        db.commit()
        db.close()
        
        # Check for high-priority security events
        for event_data in payload.events:
            if event_data.severity in ["HIGH", "CRITICAL"]:
                logger.warning(f"High-priority security event from {payload.agent_id}: {event_data.event_type}")
                # TODO: Trigger immediate analysis and potential AI response
        
        return {"success": True, "events_processed": len(payload.events)}
        
    except Exception as e:
        logger.error(f"Error processing security events: {e}")
        raise HTTPException(status_code=500, detail="Failed to process security events")

@app.get("/api/v1/commands/{agent_id}", response_model=List[CommandResponse])
async def get_pending_commands(
    agent_id: str,
    limit: int = 10,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """Get pending commands for agent"""
    try:
        # Verify agent ID matches token
        if agent_id != token_data.get("agent_id"):
            raise HTTPException(status_code=403, detail="Agent ID mismatch")
        
        db = SessionLocal()
        
        # Get pending commands
        commands = db.query(Command).filter(
            Command.agent_id == agent_id,
            Command.status == "pending"
        ).order_by(
            # Sort by priority (critical > high > normal > low) and then by creation time
            Command.priority.desc(),
            Command.created_at.asc()
        ).limit(limit).all()
        
        command_responses = []
        for cmd in commands:
            response = CommandResponse(
                command_id=cmd.command_id,
                command_type=cmd.command_type,
                payload=cmd.payload,
                timestamp=int(cmd.created_at.timestamp()),
                priority=cmd.priority,
                requires_confirmation=cmd.requires_confirmation
            )
            command_responses.append(response)
        
        db.close()
        
        return command_responses
        
    except Exception as e:
        logger.error(f"Error fetching commands: {e}")
        raise HTTPException(status_code=500, detail="Failed to fetch commands")

@app.post("/api/v1/commands/{command_id}/ack")
async def acknowledge_command(
    command_id: str,
    ack: CommandAck,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """Acknowledge command execution"""
    try:
        db = SessionLocal()
        
        # Find and update command
        command = db.query(Command).filter(Command.command_id == command_id).first()
        if not command:
            raise HTTPException(status_code=404, detail="Command not found")
        
        # Verify agent ID matches token
        if command.agent_id != token_data.get("agent_id"):
            raise HTTPException(status_code=403, detail="Agent ID mismatch")
        
        # Update command status
        command.status = ack.status
        command.result = ack.result
        command.error_message = ack.error
        command.executed_at = datetime.fromtimestamp(ack.timestamp, tz=timezone.utc)
        command.updated_at = datetime.now(timezone.utc)
        
        db.commit()
        db.close()
        
        logger.info(f"Command {command_id} acknowledged by agent {command.agent_id}: {ack.status}")
        
        return {"success": True, "message": "Command acknowledgment received"}
        
    except Exception as e:
        logger.error(f"Error acknowledging command: {e}")
        raise HTTPException(status_code=500, detail="Failed to acknowledge command")

@app.post("/api/v1/commands")
async def create_command(
    agent_id: str,
    command_type: str,
    payload: str,
    priority: str = "normal",
    timeout_seconds: int = 300,
    requires_confirmation: bool = False,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """Create and send command to agent"""
    try:
        # Verify authorization (this endpoint should be for hub admins)
        if "commands:send" not in token_data.get("scope", []):
            raise HTTPException(status_code=403, detail="Insufficient permissions")
        
        db = SessionLocal()
        
        # Create command
        command = Command(
            command_id=str(uuid.uuid4()),
            agent_id=agent_id,
            command_type=command_type,
            payload=payload,
            priority=priority,
            timeout_seconds=timeout_seconds,
            requires_confirmation=requires_confirmation
        )
        
        db.add(command)
        db.commit()
        db.close()
        
        logger.info(f"Command created for agent {agent_id}: {command_type}")
        
        return {"command_id": command.command_id, "status": "pending"}
        
    except Exception as e:
        logger.error(f"Error creating command: {e}")
        raise HTTPException(status_code=500, detail="Failed to create command")

@app.get("/api/v1/health", response_model=HealthResponse)
async def health_check(db: Session = Depends(get_db)):
    """Health check endpoint"""
    try:
        # Count connected agents (active in last 5 minutes)
        five_minutes_ago = datetime.now(timezone.utc) - timedelta(minutes=5)
        agents_connected = db.query(AgentDevice).filter(
            AgentDevice.last_seen >= five_minutes_ago,
            AgentDevice.status == "active"
        ).count()
        
        # Count pending commands
        pending_commands = db.query(Command).filter(Command.status == "pending").count()
        
        # Count telemetry events today
        today_start = datetime.now(timezone.utc).replace(hour=0, minute=0, second=0, microsecond=0)
        telemetry_events_today = db.query(SystemTelemetry).filter(
            SystemTelemetry.created_at >= today_start
        ).count()
        
        return HealthResponse(
            status="healthy",
            timestamp=int(datetime.now(timezone.utc).timestamp()),
            version="1.0.0",
            agents_connected=agents_connected,
            pending_commands=pending_commands,
            telemetry_events_today=telemetry_events_today
        )
        
    except Exception as e:
        logger.error(f"Health check error: {e}")
        raise HTTPException(status_code=500, detail="Health check failed")

@app.get("/api/v1/agents")
async def list_agents(
    status: Optional[str] = None,
    business_criticality: Optional[str] = None,
    limit: int = 100,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """List registered agents"""
    try:
        # Verify authorization
        if "agents:read" not in token_data.get("scope", []):
            raise HTTPException(status_code=403, detail="Insufficient permissions")
        
        db = SessionLocal()
        query = db.query(AgentDevice)
        
        if status:
            query = query.filter(AgentDevice.status == status)
        if business_criticality:
            query = query.filter(AgentDevice.business_criticality == business_criticality)
        
        agents = query.order_by(AgentDevice.last_seen.desc()).limit(limit).all()
        db.close()
        
        agent_list = []
        for agent in agents:
            agent_data = {
                "agent_id": agent.agent_id,
                "device_id": agent.device_id,
                "hostname": agent.hostname,
                "os_type": agent.os_type,
                "os_version": agent.os_version,
                "status": agent.status,
                "last_seen": agent.last_seen.isoformat(),
                "business_criticality": agent.business_criticality
            }
            agent_list.append(agent_data)
        
        return {"agents": agent_list}
        
    except Exception as e:
        logger.error(f"Error listing agents: {e}")
        raise HTTPException(status_code=500, detail="Failed to list agents")

@app.post("/api/v1/ai/analyze")
async def request_ai_analysis(
    request: AIAnalysisRequest,
    token_data: Dict[str, Any] = Depends(verify_token)
):
    """Request AI analysis for agent data"""
    try:
        # Verify authorization
        if "analytics:read" not in token_data.get("scope", []):
            raise HTTPException(status_code=403, detail="Insufficient permissions")
        
        db = SessionLocal()
        
        # Create AI decision record
        ai_decision = AIDecision(
            agent_id=request.agent_id,
            decision_id=str(uuid.uuid4()),
            analysis_type=request.analysis_type,
            context=request.context,
            approval_required=True
        )
        
        # TODO: Integrate with actual AI engine
        # For now, return mock analysis
        ai_decision.recommendation = "Based on system metrics analysis, consider investigating high CPU usage patterns."
        ai_decision.confidence = 0.85
        ai_decision.actions = [
            {
                "action_type": "investigate_process",
                "parameters": {"process_pattern": "high_cpu", "threshold": 80.0}
            },
            {
                "action_type": "optimize_memory",
                "parameters": {"memory_threshold": 85.0}
            }
        ]
        
        db.add(ai_decision)
        db.commit()
        db.close()
        
        return {
            "decision_id": ai_decision.decision_id,
            "analysis_type": request.analysis_type,
            "recommendation": ai_decision.recommendation,
            "confidence": ai_decision.confidence,
            "actions": ai_decision.actions,
            "approval_required": ai_decision.approval_required
        }
        
    except Exception as e:
        logger.error(f"Error in AI analysis: {e}")
        raise HTTPException(status_code=500, detail="AI analysis failed")

if __name__ == "__main__":
    # Create directory for database
    Path(".").mkdir(exist_ok=True)
    
    # Run the server
    uvicorn.run(
        "main:app",
        host="0.0.0.0",
        port=8000,
        reload=False,
        log_level="info"
    )
