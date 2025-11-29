# AutoAgent + ExoStack Integration Platform

A unified AI-native device and infrastructure platform combining AutoAgent (C-based system agent) with ExoStack (Python-based AI orchestration platform).

**Author**: MiniMax Agent  
**Version**: 1.0.0  
**Date**: 2025-11-29  

## Overview

This integration creates a comprehensive platform that enables:

- **AI-Driven OS Management**: AutoAgent detects issues → ExoStack decides fixes → AutoAgent executes
- **Real-Time Event Processing**: Millions of agents sending telemetry to centralized AI engine
- **Zero-Trust Security**: Certificate-based authentication and encrypted communications
- **Automated Healing**: Self-healing systems with AI-driven decision making
- **Unified Device Graph**: Real-time knowledge graph of devices, processes, and relationships

## Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                    AutoAgent (C-Based)                         │
├─────────────────────────────────────────────────────────────────┤
│  System Monitoring │ Security │ Auto-Healing │ Remote Desktop │
├─────────────────────────────────────────────────────────────────┤
│                    Communication Layer                         │
│           (gRPC/REST + TLS + JWT Authentication)              │
├─────────────────────────────────────────────────────────────────┤
│                   ExoStack (Python-Based)                     │
├─────────────────────────────────────────────────────────────────┤
│  AI Engine │ Event Bus │ Device Graph │ Command Distribution  │
└─────────────────────────────────────────────────────────────────┘
```

## Components

### 1. ExoStack Integration Server (`exostack_integration/`)
- **Language**: Python 3.8+
- **Framework**: FastAPI + SQLAlchemy + PostgreSQL/SQLite
- **Features**:
  - REST API for telemetry collection
  - Real-time command distribution
  - Device registration and authentication
  - AI decision tracking
  - Security event processing

### 2. AutoAgent Client Library (`autoagent_integration/`)
- **Language**: C11
- **Dependencies**: libcurl, json-c, OpenSSL
- **Features**:
  - System telemetry collection
  - Command execution interface
  - Security event reporting
  - Secure communication with ExoStack

## Quick Start

### Prerequisites

#### For ExoStack Integration Server:
```bash
# Python 3.8+
sudo apt install python3 python3-pip

# Install dependencies
cd exostack_integration
pip install -r requirements.txt
```

#### For AutoAgent Client Library:
```bash
# Build tools and dependencies
sudo apt install build-essential libcurl4-openssl-dev libjson-c-dev

# Build the library
cd autoagent_integration
make setup
make
```

### Running the Integration

#### 1. Start the ExoStack Integration Server
```bash
cd exostack_integration
python3 main.py
```

The server will start on `http://localhost:8000` by default.

#### 2. Build and Run the Demo Client
```bash
cd autoagent_integration
make demo
./demo
```

## API Documentation

### REST API Endpoints

#### Device Registration
```bash
POST /api/v1/auth/register
Content-Type: application/json

{
  "device_id": "device-001",
  "hostname": "demo-host",
  "os_type": "Linux",
  "os_version": "Ubuntu 20.04.3 LTS",
  "cpu_model": "Intel Core i7-9700K",
  "memory_total": 16384,
  "disk_total": 512000,
  "agent_version": "1.0.0",
  "security_level": "standard",
  "business_criticality": "medium"
}
```

#### System Telemetry
```bash
POST /api/v1/telemetry/system
Authorization: Bearer <jwt_token>

{
  "agent_id": "device-001",
  "timestamp": 1701234567,
  "system": {
    "cpu_usage_percent": 45.7,
    "memory_usage_percent": 67.3,
    "disk_usage_percent": 34.2,
    "network_bytes_sent": 1024000,
    "network_bytes_recv": 2048000,
    "load_average_1min": 1.2,
    "process_count": 143,
    "thread_count": 892,
    "uptime_seconds": 123456
  },
  "processes": [
    {
      "pid": 1234,
      "name": "chrome",
      "command_line": "/usr/bin/chrome",
      "user": "demo-user",
      "cpu_percent": 15.3,
      "memory_percent": 8.7,
      "status": "running",
      "risk_score": 0.1
    }
  ]
}
```

#### Security Events
```bash
POST /api/v1/telemetry/security
Authorization: Bearer <jwt_token>

{
  "agent_id": "device-001",
  "timestamp": 1701234567,
  "events": [
    {
      "event_id": "sec-001",
      "event_type": "suspicious_login",
      "severity": "HIGH",
      "description": "Multiple failed login attempts",
      "source_ip": "192.168.1.100",
      "risk_score": 0.85,
      "false_positive_probability": 0.05
    }
  ]
}
```

#### Command Execution
```bash
GET /api/v1/commands/{agent_id}
Authorization: Bearer <jwt_token>

# Response
[
  {
    "command_id": "cmd-123",
    "command_type": "restart_service",
    "payload": "{\"service\": \"nginx\"}",
    "timestamp": 1701234567,
    "priority": "high",
    "requires_confirmation": false
  }
]
```

### C Client Library Usage

```c
#include "exostack_client.h"

// Initialize client
exostack_client_t* client = exostack_client_init(
    "http://localhost:8000",  // Server URL
    30,                        // Timeout
    false                      // SSL verification
);

// Register device
exostack_device_info_t device_info = {
    .device_id = "device-001",
    .hostname = "my-host",
    .os_type = "Linux",
    .os_version = "Ubuntu 20.04",
    .agent_version = "1.0.0"
};

char token[EXOSTACK_TOKEN_SIZE];
exostack_register_device(client, &device_info, token, sizeof(token));
exostack_set_token(client, token);

// Send telemetry
exostack_system_metrics_t metrics = {
    .cpu_usage_percent = 45.7,
    .memory_usage_percent = 67.3,
    .disk_usage_percent = 34.2,
    // ... other metrics
};

exostack_send_system_telemetry(client, "device-001", time(NULL), &metrics, NULL, 0);

// Get and execute commands
exostack_command_t commands[10];
int command_count = 0;
exostack_get_commands(client, "device-001", commands, 10, &command_count);

// Execute commands and acknowledge
for (int i = 0; i < command_count; i++) {
    // Execute command...
    // Then acknowledge
    exostack_acknowledge_command(client, commands[i].command_id, "success", 
                                "Command executed successfully", NULL, time(NULL));
}

// Cleanup
exostack_client_free(client);
```

## Security Model

### Zero-Trust Architecture
1. **Certificate-Based Authentication**: Each device has unique certificates
2. **JWT Token Management**: Time-limited access tokens
3. **Encrypted Communications**: All data encrypted in transit (TLS 1.3)
4. **Device Attestation**: Hardware fingerprint verification

### Security Levels
- **Critical**: Production systems with business-critical applications
- **High**: Servers with sensitive data
- **Medium**: Standard workstations and servers
- **Low**: Development and testing environments

## Configuration

### Environment Variables

#### ExoStack Integration Server
```bash
export DATABASE_URL="postgresql://user:password@localhost/exostack"
export JWT_SECRET_KEY="your-secret-key"
export KAFKA_BROKERS="kafka:9092"
export REDIS_URL="redis://localhost:6379"
```

#### AutoAgent Client Library
```c
// Compile-time configuration
#define EXOSTACK_SERVER_URL "https://your-server.com"
#define EXOSTACK_API_VERSION "v1"
#define EXOSTACK_TIMEOUT_SECONDS 30
```

### Build Configuration

#### Debug Build
```bash
make debug
```

#### Production Build
```bash
make release
```

#### Cross-Platform Builds
```bash
# For ARM64
make clean
make CFLAGS="-march=armv8-a -mtune=cortex-a72"
```

## Integration Examples

### Example 1: Basic Telemetry Collection
```c
// Collect system metrics and send to ExoStack
void send_metrics() {
    exostack_system_metrics_t metrics = {0};
    
    // Get actual system metrics using system APIs
    get_cpu_usage(&metrics.cpu_usage_percent);
    get_memory_usage(&metrics.memory_usage_percent);
    get_disk_usage(&metrics.disk_usage_percent);
    
    // Send to ExoStack
    exostack_send_system_telemetry(client, agent_id, time(NULL), &metrics, NULL, 0);
}
```

### Example 2: Security Event Reporting
```c
// Report security events to ExoStack
void report_security_event(const char* event_type, security_severity_t severity) {
    exostack_security_event_t event = {0};
    strcpy(event.event_id, generate_uuid());
    strcpy(event.event_type, event_type);
    event.severity = severity;
    strcpy(event.description, "Security event detected");
    event.risk_score = calculate_risk_score();
    
    exostack_send_security_events(client, agent_id, time(NULL), &event, 1);
}
```

### Example 3: Command Execution
```c
// Execute commands from ExoStack
void process_commands() {
    exostack_command_t commands[10];
    int count = 0;
    
    if (exostack_get_commands(client, agent_id, commands, 10, &count) == EXOSTACK_SUCCESS) {
        for (int i = 0; i < count; i++) {
            char result[1024];
            bool success = execute_command(commands[i], result, sizeof(result));
            
            exostack_acknowledge_command(client, commands[i].command_id,
                                        success ? "success" : "failed",
                                        success ? result : "",
                                        success ? NULL : "Command execution failed",
                                        time(NULL));
        }
    }
}
```

## Monitoring and Observability

### Metrics
- Agent connection status
- Telemetry send success rate
- Command execution latency
- Security event frequency
- AI decision confidence scores

### Health Checks
```bash
# Check ExoStack server health
curl http://localhost:8000/api/v1/health

# Check client connectivity
./demo --health-check
```

### Logging
- **Application Logs**: Structured logging with correlation IDs
- **Security Logs**: All authentication and authorization events
- **Performance Logs**: Latency and throughput metrics
- **Error Logs**: Detailed error information with stack traces

## Deployment

### Kubernetes Deployment
```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: exostack-integration
spec:
  replicas: 3
  selector:
    matchLabels:
      app: exostack-integration
  template:
    metadata:
      labels:
        app: exostack-integration
    spec:
      containers:
      - name: exostack-integration
        image: exostack/integration:latest
        ports:
        - containerPort: 8000
        env:
        - name: DATABASE_URL
          valueFrom:
            secretKeyRef:
              name: exostack-secrets
              key: database-url
```

### Docker Deployment
```bash
# Build ExoStack server image
docker build -t exostack/integration:latest exostack_integration/

# Build AutoAgent client image
docker build -t autoagent/client:latest autoagent_integration/

# Run with docker-compose
docker-compose up -d
```

## Troubleshooting

### Common Issues

#### Connection Refused
```bash
# Check if server is running
netstat -tlnp | grep 8000

# Check firewall settings
sudo ufw status

# Verify server logs
tail -f /var/log/exostack/server.log
```

#### Authentication Failures
```bash
# Verify JWT token generation
curl -H "Content-Type: application/json" \
     -X POST http://localhost:8000/api/v1/auth/register \
     -d '{"device_id":"test-001","hostname":"test-host","os_type":"Linux","os_version":"Ubuntu","agent_version":"1.0.0"}'
```

#### Build Failures
```bash
# Check dependencies
make check-deps

# Install missing dependencies
sudo apt-get install build-essential libcurl4-openssl-dev libjson-c-dev

# Clean and rebuild
make clean && make
```

### Debug Mode
```bash
# Enable debug logging
export EXOSTACK_DEBUG=1
export LOG_LEVEL=DEBUG

# Run with verbose output
./demo --verbose --debug
```

## Performance Optimization

### Scaling Considerations
- **Database**: Use PostgreSQL for production, configure connection pooling
- **Message Queue**: Implement Kafka for high-volume event processing
- **Caching**: Use Redis for session management and hot data
- **Load Balancing**: Deploy multiple server instances behind load balancer

### Optimization Tips
1. **Batch Telemetry**: Send metrics in batches rather than individually
2. **Connection Pooling**: Maintain persistent connections between agents and server
3. **Compression**: Enable gzip compression for large payloads
4. **Async Processing**: Use asynchronous processing for non-critical operations

## Contributing

1. Fork the repository
2. Create feature branch (`git checkout -b feature/amazing-feature`)
3. Commit changes (`git commit -m 'Add amazing feature'`)
4. Push to branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

### Code Style
- **C Code**: Follow C11 standard with proper error handling
- **Python Code**: Follow PEP 8 with type hints
- **Documentation**: Comprehensive docstrings and comments

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Support

- **Documentation**: [https://docs.exostack.ai](https://docs.exostack.ai)
- **Issues**: [GitHub Issues](https://github.com/your-org/autoagent-exostack/issues)
- **Discussions**: [GitHub Discussions](https://github.com/your-org/autoagent-exostack/discussions)

## Roadmap

### Phase 1: Core Integration ✅
- [x] Basic telemetry collection
- [x] Command execution
- [x] Security event reporting
- [x] Authentication and authorization

### Phase 2: AI Integration (In Progress)
- [ ] Real-time AI decision making
- [ ] Automated action pipelines
- [ ] Machine learning model integration
- [ ] Predictive analytics

### Phase 3: Advanced Features
- [ ] Global device graph implementation
- [ ] Multi-tenant support
- [ ] Advanced security analytics
- [ ] Performance optimization

### Phase 4: Ecosystem Integration
- [ ] Third-party integrations (Datadog, Splunk, etc.)
- [ ] Mobile app for monitoring
- [ ] Advanced dashboard and reporting
- [ ] Marketplace for extensions

---

**Made with ❤️ by MiniMax Agent**
