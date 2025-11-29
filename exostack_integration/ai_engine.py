"""
AI Decision Engine for the Full AI-Native Device + Infrastructure Platform
Provides intelligent automation, anomaly detection, and automated remediation
"""
import json
import logging
from datetime import datetime, timedelta
from typing import Dict, List, Any, Optional, Tuple
from dataclasses import dataclass
from enum import Enum
import math
import statistics
import threading
import asyncio
import queue
import time

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

class AnomalyType(Enum):
    """Types of anomalies that can be detected"""
    CPU_SPIKE = "cpu_spike"
    MEMORY_LEAK = "memory_leak"
    DISK_SPACE_LOW = "disk_space_low"
    NETWORK_ANOMALY = "network_anomaly"
    PROCESS_ANOMALY = "process_anomaly"
    SECURITY_BREACH = "security_breach"
    PERFORMANCE_DEGRADATION = "performance_degradation"

class SeverityLevel(Enum):
    """Severity levels for incidents"""
    INFO = "info"
    LOW = "low"
    MEDIUM = "medium"
    HIGH = "high"
    CRITICAL = "critical"

@dataclass
class TelemetryPoint:
    """Individual telemetry data point"""
    timestamp: datetime
    cpu_usage: float
    memory_usage: float
    disk_usage: float
    network_in: float
    network_out: float
    process_count: int
    load_average: float

@dataclass
class AnomalyDetection:
    """Anomaly detection result"""
    device_id: str
    anomaly_type: AnomalyType
    severity: SeverityLevel
    confidence: float  # 0.0 to 1.0
    description: str
    timestamp: datetime
    data: Dict[str, Any]

@dataclass
class RemediationAction:
    """Automated remediation action"""
    device_id: str
    action_type: str
    parameters: Dict[str, Any]
    priority: int
    estimated_duration: int  # seconds
    description: str

@dataclass
class AIInsight:
    """AI-generated insight or recommendation"""
    device_id: str
    insight_type: str
    title: str
    description: str
    confidence: float
    recommendation: str
    priority: int
    timestamp: datetime

class AnomalyDetector:
    """Real-time anomaly detection engine"""
    
    def __init__(self, window_size: int = 50):
        self.window_size = window_size
        self.device_metrics = {}
        self.lock = threading.Lock()
    
    def add_telemetry(self, device_id: str, telemetry: Dict[str, Any]) -> List[AnomalyDetection]:
        """Add telemetry data and detect anomalies"""
        with self.lock:
            if device_id not in self.device_metrics:
                self.device_metrics[device_id] = []
            
            # Convert telemetry to TelemetryPoint
            point = TelemetryPoint(
                timestamp=datetime.fromtimestamp(telemetry.get('timestamp', time.time())),
                cpu_usage=telemetry.get('cpu_usage', 0.0),
                memory_usage=telemetry.get('memory_usage', 0.0),
                disk_usage=telemetry.get('disk_usage', 0.0),
                network_in=telemetry.get('network_in', 0.0),
                network_out=telemetry.get('network_out', 0.0),
                process_count=telemetry.get('process_count', 0),
                load_average=telemetry.get('load_average', 0.0)
            )
            
            self.device_metrics[device_id].append(point)
            
            # Keep only the most recent data points
            if len(self.device_metrics[device_id]) > self.window_size:
                self.device_metrics[device_id] = self.device_metrics[device_id][-self.window_size:]
            
            # Detect anomalies
            return self._detect_anomalies(device_id, point)
    
    def _detect_anomalies(self, device_id: str, current_point: TelemetryPoint) -> List[AnomalyDetection]:
        """Detect anomalies based on current telemetry point"""
        anomalies = []
        metrics = self.device_metrics[device_id]
        
        if len(metrics) < 10:  # Need enough data for analysis
            return anomalies
        
        # CPU Spike Detection
        cpu_anomaly = self._detect_cpu_spike(metrics, current_point)
        if cpu_anomaly:
            anomalies.append(cpu_anomaly)
        
        # Memory Leak Detection
        memory_anomaly = self._detect_memory_leak(metrics, current_point)
        if memory_anomaly:
            anomalies.append(memory_anomaly)
        
        # Disk Space Low Detection
        disk_anomaly = self._detect_disk_space_low(metrics, current_point)
        if disk_anomaly:
            anomalies.append(disk_anomaly)
        
        # Performance Degradation Detection
        perf_anomaly = self._detect_performance_degradation(metrics, current_point)
        if perf_anomaly:
            anomalies.append(perf_anomaly)
        
        return anomalies
    
    def _detect_cpu_spike(self, metrics: List[TelemetryPoint], current: TelemetryPoint) -> Optional[AnomalyDetection]:
        """Detect CPU usage spikes"""
        cpu_values = [m.cpu_usage for m in metrics[-20:]]  # Last 20 points
        
        # For demo purposes, use relaxed criteria
        if len(cpu_values) < 5:
            # If insufficient historical data, use absolute thresholds
            if current.cpu_usage > 90.0:
                return AnomalyDetection(
                    device_id="",
                    anomaly_type=AnomalyType.CPU_SPIKE,
                    severity=SeverityLevel.HIGH if current.cpu_usage > 95 else SeverityLevel.MEDIUM,
                    confidence=0.8,
                    description=f"High CPU usage detected: {current.cpu_usage:.1f}%",
                    timestamp=current.timestamp,
                    data={
                        'current_cpu': current.cpu_usage,
                        'threshold': 90.0,
                        'demo_mode': True
                    }
                )
            return None
        
        mean_cpu = statistics.mean(cpu_values)
        std_cpu = statistics.stdev(cpu_values) if len(cpu_values) > 1 else 0
        
        # Detect spike: current CPU > mean + 2*std and > 80%
        if (current.cpu_usage > mean_cpu + 2 * std_cpu and 
            current.cpu_usage > 80.0):
            
            confidence = min(1.0, (current.cpu_usage - mean_cpu) / (3 * std_cpu)) if std_cpu > 0 else 0.5
            
            return AnomalyDetection(
                device_id="",
                anomaly_type=AnomalyType.CPU_SPIKE,
                severity=SeverityLevel.HIGH if current.cpu_usage > 95 else SeverityLevel.MEDIUM,
                confidence=confidence,
                description=f"CPU usage spike detected: {current.cpu_usage:.1f}% (baseline: {mean_cpu:.1f}%)",
                timestamp=current.timestamp,
                data={
                    'current_cpu': current.cpu_usage,
                    'baseline_mean': mean_cpu,
                    'baseline_std': std_cpu,
                    'spike_magnitude': current.cpu_usage - mean_cpu
                }
            )
        
        return None
    
    def _detect_memory_leak(self, metrics: List[TelemetryPoint], current: TelemetryPoint) -> Optional[AnomalyDetection]:
        """Detect memory usage patterns indicating memory leaks"""
        # For demo purposes, use more relaxed criteria
        if len(metrics) < 10:  # Reduced from 30
            # Use absolute threshold for demo
            if current.memory_usage > 85.0:
                return AnomalyDetection(
                    device_id="",
                    anomaly_type=AnomalyType.MEMORY_LEAK,
                    severity=SeverityLevel.HIGH if current.memory_usage > 90 else SeverityLevel.MEDIUM,
                    confidence=0.8,
                    description=f"High memory usage detected: {current.memory_usage:.1f}%",
                    timestamp=current.timestamp,
                    data={
                        'current_memory': current.memory_usage,
                        'threshold': 85.0,
                        'demo_mode': True
                    }
                )
            return None
        
        # Check for continuous upward trend in memory usage
        recent_metrics = metrics[-min(30, len(metrics)):]
        memory_values = [m.memory_usage for m in recent_metrics]
        
        # Calculate trend (slope of linear regression)
        n = len(memory_values)
        x_values = list(range(n))
        
        # Linear regression: y = ax + b
        x_mean = statistics.mean(x_values)
        y_mean = statistics.mean(memory_values)
        
        numerator = sum((x_values[i] - x_mean) * (memory_values[i] - y_mean) for i in range(n))
        denominator = sum((x_values[i] - x_mean) ** 2 for i in range(n))
        
        if denominator == 0:
            return None
        
        slope = numerator / denominator
        
        # Positive slope indicates increasing memory usage
        # Threshold: slope > 0.3% per sample point (reduced from 0.5)
        if slope > 0.3 and current.memory_usage > 80.0:
            confidence = min(1.0, slope / 1.0)  # Normalize confidence
            
            return AnomalyDetection(
                device_id="",
                anomaly_type=AnomalyType.MEMORY_LEAK,
                severity=SeverityLevel.HIGH,
                confidence=confidence,
                description=f"Potential memory leak: memory usage increasing by {slope:.2f}% per check",
                timestamp=current.timestamp,
                data={
                    'current_memory': current.memory_usage,
                    'trend_slope': slope,
                    'window_size': len(memory_values)
                }
            )
        
        return None
    
    def _detect_disk_space_low(self, metrics: List[TelemetryPoint], current: TelemetryPoint) -> Optional[AnomalyDetection]:
        """Detect low disk space"""
        if current.disk_usage > 90.0:
            severity = SeverityLevel.CRITICAL if current.disk_usage > 95 else SeverityLevel.HIGH
            confidence = min(1.0, (current.disk_usage - 85) / 15)  # Scale between 85% and 100%
            
            return AnomalyDetection(
                device_id="",
                anomaly_type=AnomalyType.DISK_SPACE_LOW,
                severity=severity,
                confidence=confidence,
                description=f"Low disk space: {current.disk_usage:.1f}% used",
                timestamp=current.timestamp,
                data={
                    'disk_usage': current.disk_usage,
                    'available_space': 100 - current.disk_usage
                }
            )
        
        return None
    
    def _detect_performance_degradation(self, metrics: List[TelemetryPoint], current: TelemetryPoint) -> Optional[AnomalyDetection]:
        """Detect overall performance degradation"""
        if len(metrics) < 15:
            return None
        
        # Calculate composite performance score
        recent_metrics = metrics[-15:]
        
        cpu_scores = [100 - m.cpu_usage for m in recent_metrics]
        memory_scores = [100 - m.memory_usage for m in recent_metrics]
        load_scores = [max(0, 100 - m.load_average * 20) for m in recent_metrics]  # Assume 5 = 100% load
        
        # Weighted performance score
        performance_scores = [
            0.4 * cpu + 0.4 * memory + 0.2 * load 
            for cpu, memory, load in zip(cpu_scores, memory_scores, load_scores)
        ]
        
        current_score = 0.4 * (100 - current.cpu_usage) + 0.4 * (100 - current.memory_usage) + 0.2 * max(0, 100 - current.load_average * 20)
        
        # Compare current score to recent average
        avg_score = statistics.mean(performance_scores[:-1])  # Exclude current point
        
        if current_score < avg_score - 20:  # 20 point degradation
            confidence = min(1.0, (avg_score - current_score) / 30)
            
            return AnomalyDetection(
                device_id="",
                anomaly_type=AnomalyType.PERFORMANCE_DEGRADATION,
                severity=SeverityLevel.MEDIUM if (avg_score - current_score) < 30 else SeverityLevel.HIGH,
                confidence=confidence,
                description=f"Performance degradation detected: score {current_score:.1f} (baseline: {avg_score:.1f})",
                timestamp=current.timestamp,
                data={
                    'current_score': current_score,
                    'baseline_score': avg_score,
                    'degradation': avg_score - current_score,
                    'cpu_contribution': 100 - current.cpu_usage,
                    'memory_contribution': 100 - current.memory_usage,
                    'load_contribution': max(0, 100 - current.load_average * 20)
                }
            )
        
        return None

class RemediationEngine:
    """Automated remediation action engine"""
    
    def __init__(self):
        self.actions_queue = queue.PriorityQueue()
        self.action_handlers = {
            'restart_service': self._restart_service,
            'kill_process': self._kill_process,
            'clear_cache': self._clear_cache,
            'restart_device': self._restart_device,
            'scale_resources': self._scale_resources,
            'network_isolation': self._network_isolation,
            'security_scan': self._security_scan,
            'update_system': self._update_system
        }
    
    def generate_remediation_actions(self, anomalies: List[AnomalyDetection]) -> List[RemediationAction]:
        """Generate remediation actions based on detected anomalies"""
        actions = []
        
        for anomaly in anomalies:
            if anomaly.confidence < 0.7:  # Only act on high-confidence anomalies
                continue
            
            if anomaly.anomaly_type == AnomalyType.CPU_SPIKE:
                actions.append(RemediationAction(
                    device_id=anomaly.device_id,
                    action_type='restart_service',
                    parameters={'service_name': 'cpu_intensive_process'},
                    priority=1,
                    estimated_duration=30,
                    description="Restart CPU-intensive processes"
                ))
            
            elif anomaly.anomaly_type == AnomalyType.MEMORY_LEAK:
                actions.append(RemediationAction(
                    device_id=anomaly.device_id,
                    action_type='kill_process',
                    parameters={'memory_threshold': 80},
                    priority=1,
                    estimated_duration=10,
                    description="Kill processes with high memory usage"
                ))
            
            elif anomaly.anomaly_type == AnomalyType.DISK_SPACE_LOW:
                actions.append(RemediationAction(
                    device_id=anomaly.device_id,
                    action_type='clear_cache',
                    parameters={'clear_logs': True, 'clear_temp': True},
                    priority=2,
                    estimated_duration=60,
                    description="Clear system cache and temporary files"
                ))
            
            elif anomaly.anomaly_type == AnomalyType.SECURITY_BREACH:
                actions.append(RemediationAction(
                    device_id=anomaly.device_id,
                    action_type='network_isolation',
                    parameters={'isolate_device': True},
                    priority=1,
                    estimated_duration=5,
                    description="Isolate device from network for security"
                ))
        
        return sorted(actions, key=lambda x: x.priority)
    
    async def execute_action(self, action: RemediationAction) -> bool:
        """Execute a remediation action"""
        logger.info(f"Executing remediation action: {action.action_type} on device {action.device_id}")
        
        handler = self.action_handlers.get(action.action_type)
        if not handler:
            logger.error(f"No handler found for action type: {action.action_type}")
            return False
        
        try:
            result = await handler(action)
            logger.info(f"Action {action.action_type} completed successfully")
            return result
        except Exception as e:
            logger.error(f"Action {action.action_type} failed: {str(e)}")
            return False
    
    async def _restart_service(self, action: RemediationAction) -> bool:
        """Restart a service"""
        # Simulate service restart
        await asyncio.sleep(2)
        logger.info(f"Restarted service with parameters: {action.parameters}")
        return True
    
    async def _kill_process(self, action: RemediationAction) -> bool:
        """Kill high-memory processes"""
        # Simulate process termination
        await asyncio.sleep(1)
        logger.info(f"Killed processes with parameters: {action.parameters}")
        return True
    
    async def _clear_cache(self, action: RemediationAction) -> bool:
        """Clear system cache"""
        # Simulate cache clearing
        await asyncio.sleep(3)
        logger.info(f"Cleared cache with parameters: {action.parameters}")
        return True
    
    async def _restart_device(self, action: RemediationAction) -> bool:
        """Restart the device"""
        # Simulate device restart (dangerous operation)
        await asyncio.sleep(5)
        logger.info(f"Restarted device with parameters: {action.parameters}")
        return True
    
    async def _scale_resources(self, action: RemediationAction) -> bool:
        """Scale system resources"""
        # Simulate resource scaling
        await asyncio.sleep(2)
        logger.info(f"Scaled resources with parameters: {action.parameters}")
        return True
    
    async def _network_isolation(self, action: RemediationAction) -> bool:
        """Isolate device from network"""
        # Simulate network isolation
        await asyncio.sleep(1)
        logger.info(f"Isolated device from network with parameters: {action.parameters}")
        return True
    
    async def _security_scan(self, action: RemediationAction) -> bool:
        """Perform security scan"""
        # Simulate security scan
        await asyncio.sleep(10)
        logger.info(f"Performed security scan with parameters: {action.parameters}")
        return True
    
    async def _update_system(self, action: RemediationAction) -> bool:
        """Update system packages"""
        # Simulate system update
        await asyncio.sleep(15)
        logger.info(f"Updated system with parameters: {action.parameters}")
        return True

class PredictiveAnalyzer:
    """Predictive analysis for future issues"""
    
    def __init__(self):
        self.device_history = {}
    
    def analyze_trends(self, device_id: str, metrics_history: List[Dict[str, Any]]) -> List[AIInsight]:
        """Analyze trends and generate predictive insights"""
        insights = []
        
        if len(metrics_history) < 20:
            return insights
        
        # Analyze CPU trend
        cpu_trend = self._analyze_cpu_trend(metrics_history)
        if cpu_trend:
            insights.append(cpu_trend)
        
        # Analyze memory trend
        memory_trend = self._analyze_memory_trend(metrics_history)
        if memory_trend:
            insights.append(memory_trend)
        
        # Analyze disk space trend
        disk_trend = self._analyze_disk_trend(metrics_history)
        if disk_trend:
            insights.append(disk_trend)
        
        return insights
    
    def _analyze_cpu_trend(self, history: List[Dict[str, Any]]) -> Optional[AIInsight]:
        """Analyze CPU usage trends"""
        cpu_values = [m.get('cpu_usage', 0) for m in history]
        
        if len(cpu_values) < 20:
            return None
        
        # Calculate trend over time
        recent_cpu = statistics.mean(cpu_values[-10:])
        historical_cpu = statistics.mean(cpu_values[:-10])
        
        trend = recent_cpu - historical_cpu
        
        if trend > 10:  # Increasing trend
            return AIInsight(
                device_id="",
                insight_type="trend_analysis",
                title="CPU Usage Increasing",
                description=f"CPU usage has increased by {trend:.1f}% over recent period",
                recommendation="Consider optimizing CPU-intensive processes or scaling resources",
                confidence=0.8,
                priority=2,
                timestamp=datetime.now()
            )
        
        return None
    
    def _analyze_memory_trend(self, history: List[Dict[str, Any]]) -> Optional[AIInsight]:
        """Analyze memory usage trends"""
        memory_values = [m.get('memory_usage', 0) for m in history]
        
        if len(memory_values) < 20:
            return None
        
        recent_memory = statistics.mean(memory_values[-10:])
        historical_memory = statistics.mean(memory_values[:-10])
        
        trend = recent_memory - historical_memory
        
        if trend > 15:  # Significant increasing trend
            return AIInsight(
                device_id="",
                insight_type="trend_analysis",
                title="Memory Usage Rising",
                description=f"Memory usage has increased by {trend:.1f}% over recent period",
                recommendation="Monitor for memory leaks and consider memory optimization",
                confidence=0.75,
                priority=2,
                timestamp=datetime.now()
            )
        
        return None
    
    def _analyze_disk_trend(self, history: List[Dict[str, Any]]) -> Optional[AIInsight]:
        """Analyze disk space trends"""
        disk_values = [m.get('disk_usage', 0) for m in history]
        
        if len(disk_values) < 20:
            return None
        
        recent_disk = statistics.mean(disk_values[-10:])
        historical_disk = statistics.mean(disk_values[:-10])
        
        trend = recent_disk - historical_disk
        
        # Project when disk will reach 90% capacity
        if trend > 0 and recent_disk > 70:
            days_to_90_percent = (90 - recent_disk) / (trend / 10)  # Assuming daily checks
            
            if days_to_90_percent < 30:  # Less than a month
                return AIInsight(
                    device_id="",
                    insight_type="capacity_planning",
                    title="Disk Space Capacity Planning",
                    description=f"Disk usage projected to reach 90% in approximately {days_to_90_percent:.0f} days",
                    recommendation="Plan disk capacity expansion or data cleanup",
                    confidence=0.7,
                    priority=1,
                    timestamp=datetime.now()
                )
        
        return None

class AIEngine:
    """Main AI engine orchestrator"""
    
    def __init__(self):
        self.anomaly_detector = AnomalyDetector()
        self.remediation_engine = RemediationEngine()
        self.predictive_analyzer = PredictiveAnalyzer()
        self.is_running = False
    
    async def process_telemetry(self, device_id: str, telemetry_data: Dict[str, Any]) -> Dict[str, Any]:
        """Process telemetry data through AI pipeline"""
        results = {
            'anomalies': [],
            'insights': [],
            'remediation_actions': [],
            'timestamp': datetime.now().isoformat()
        }
        
        # 1. Anomaly Detection
        anomalies = self.anomaly_detector.add_telemetry(device_id, telemetry_data)
        
        # Add device_id to anomalies
        for anomaly in anomalies:
            anomaly.device_id = device_id
        
        results['anomalies'] = [
            {
                'type': anomaly.anomaly_type.value,
                'severity': anomaly.severity.value,
                'confidence': anomaly.confidence,
                'description': anomaly.description,
                'timestamp': anomaly.timestamp.isoformat(),
                'data': anomaly.data
            }
            for anomaly in anomalies
        ]
        
        # 2. Predictive Analysis
        # Get historical data for this device (mock for now)
        historical_data = []  # In real implementation, fetch from database
        if len(historical_data) > 0:
            insights = self.predictive_analyzer.analyze_trends(device_id, historical_data)
            
            for insight in insights:
                insight.device_id = device_id
            
            results['insights'] = [
                {
                    'type': insight.insight_type,
                    'title': insight.title,
                    'description': insight.description,
                    'recommendation': insight.recommendation,
                    'confidence': insight.confidence,
                    'priority': insight.priority,
                    'timestamp': insight.timestamp.isoformat()
                }
                for insight in insights
            ]
        
        # 3. Remediation Actions
        if anomalies:
            actions = self.remediation_engine.generate_remediation_actions(anomalies)
            
            # Execute high-priority actions
            for action in actions:
                action.device_id = device_id
                
                # Execute action asynchronously for high-confidence, high-priority items
                if action.priority <= 2 and any(a.confidence > 0.8 for a in anomalies):
                    asyncio.create_task(self.remediation_engine.execute_action(action))
            
            results['remediation_actions'] = [
                {
                    'action_type': action.action_type,
                    'parameters': action.parameters,
                    'priority': action.priority,
                    'estimated_duration': action.estimated_duration,
                    'description': action.description
                }
                for action in actions
            ]
        
        return results
    
    def start_engine(self):
        """Start the AI engine"""
        self.is_running = True
        logger.info("AI Engine started successfully")
    
    def stop_engine(self):
        """Stop the AI engine"""
        self.is_running = False
        logger.info("AI Engine stopped")

# Global AI engine instance
ai_engine = AIEngine()