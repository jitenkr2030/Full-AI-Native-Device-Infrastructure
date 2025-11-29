#!/usr/bin/env python3
"""
Simple startup script for the AI-Native Platform
"""
import sys
import os
import time
import subprocess
import signal
import threading

# Add current directory to path
sys.path.append('/workspace/exostack_integration')

from enhanced_server import start_server

def signal_handler(signum, frame):
    """Handle shutdown signals"""
    print("\nShutting down server...")
    sys.exit(0)

def start_background_server():
    """Start server in background thread"""
    import http.server
    import socketserver
    from enhanced_server import PlatformHTTPRequestHandler, ai_engine
    
    # Start AI engine
    ai_engine.start_engine()
    
    # Start HTTP server
    with socketserver.TCPServer(("", 8080), PlatformHTTPRequestHandler) as httpd:
        print("Server started on http://localhost:8080")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("Server stopped")

if __name__ == "__main__":
    # Register signal handlers
    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)
    
    print("Starting AI-Native Device + Infrastructure Platform...")
    
    # Start server in background
    server_thread = threading.Thread(target=start_background_server, daemon=True)
    server_thread.start()
    
    print("Platform started successfully!")
    print("Dashboard: http://localhost:8080/dashboard.html")
    print("API Health: http://localhost:8080/health")
    print("Press Ctrl+C to stop")
    
    try:
        # Keep main thread alive
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("\nShutting down...")
        ai_engine.stop_engine()