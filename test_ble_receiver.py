#!/usr/bin/env python3
"""
BLE Receiver Test Script for IoT Aircraft Engine ITT Monitor
=============================================================

This script connects to the micro:bit BLE peripheral and receives
temperature + status notifications.

Requirements:
    pip install bleak

Usage:
    python test_ble_receiver.py

The script will:
1. Search for "JET_ENGINE_SENSOR" BLE device
2. Connect to it
3. Enable notifications on the data characteristic
4. Print decoded temperature and status in real-time
"""

import asyncio
import struct
from bleak import BleakScanner, BleakClient

# BLE Service and Characteristic UUIDs (from ble_transport.c)
SERVICE_UUID = "7a6b1001-9c2a-4c3b-9f1e-0a2b3c4d5e6f"
DATA_CHAR_UUID = "7a6b1002-9c2a-4c3b-9f1e-0a2b3c4d5e6f"

# Status codes
STATUS_NAMES = {
    0: "IDLE",
    1: "STARTUP",
    2: "CRUISE",
    3: "EMERGENCY"
}

def decode_payload(data: bytes):
    """
    Decode 3-byte BLE payload.
    
    Format:
        byte[0] = Temperature LSB (little-endian)
        byte[1] = Temperature MSB
        byte[2] = Status (0=IDLE, 1=STARTUP, 2=CRUISE, 3=EMERGENCY)
    
    Args:
        data: 3-byte payload from BLE notification
        
    Returns:
        tuple: (temperature_celsius, status_code, status_name)
    """
    if len(data) < 3:
        return None, None, "INVALID_PAYLOAD"
    
    # Decode temperature (16-bit little-endian signed integer)
    temp_celsius = struct.unpack('<h', data[0:2])[0]
    
    # Decode status
    status_code = data[2]
    status_name = STATUS_NAMES.get(status_code, f"UNKNOWN({status_code})")
    
    return temp_celsius, status_code, status_name


def notification_handler(sender, data: bytearray):
    """Handle incoming BLE notifications."""
    temp, status_code, status_name = decode_payload(data)
    
    # Format output with color coding
    if status_name == "EMERGENCY":
        status_display = f"\033[91m{status_name}\033[0m"  # Red
    elif status_name == "STARTUP":
        status_display = f"\033[93m{status_name}\033[0m"  # Yellow
    elif status_name == "CRUISE":
        status_display = f"\033[92m{status_name}\033[0m"  # Green
    else:
        status_display = f"\033[94m{status_name}\033[0m"  # Blue (IDLE)
    
    # Display temperature with alarm indicator
    temp_display = f"{temp}°C"
    if temp >= 800:
        temp_display = f"\033[91m{temp_display} ⚠️  ALARM\033[0m"
    
    # Print formatted data
    print(f"[{status_display:20s}] Temperature: {temp_display:20s} | Raw: {data.hex()}")


async def find_device(device_name="JET_ENGINE_SENSOR", timeout=10.0):
    """Search for BLE device by name."""
    print(f"Scanning for '{device_name}'...")
    
    devices = await BleakScanner.discover(timeout=timeout)
    
    for device in devices:
        if device.name == device_name:
            print(f"✓ Found device: {device.name} ({device.address})")
            return device
    
    return None


async def main():
    """Main BLE receiver loop."""
    print("=" * 70)
    print("    IoT Aircraft Engine ITT Monitor - BLE Receiver Test")
    print("=" * 70)
    
    # Find the micro:bit
    device = await find_device()
    if not device:
        print("✗ Device not found. Make sure the micro:bit is powered on and advertising.")
        return
    
    # Connect to device
    print(f"\nConnecting to {device.address}...")
    async with BleakClient(device.address) as client:
        print(f"✓ Connected to {device.name}")
        
        # Verify service exists
        services = client.services
        if SERVICE_UUID not in [str(s.uuid) for s in services]:
            print(f"✗ Service {SERVICE_UUID} not found!")
            return
        
        print(f"✓ Found service: {SERVICE_UUID}")
        
        # Enable notifications
        print(f"✓ Enabling notifications on {DATA_CHAR_UUID}...")
        await client.start_notify(DATA_CHAR_UUID, notification_handler)
        
        print("\n" + "=" * 70)
        print("Receiving data... (Press Ctrl+C to stop)")
        print("=" * 70 + "\n")
        
        # Keep running until interrupted
        try:
            while True:
                await asyncio.sleep(1)
        except KeyboardInterrupt:
            print("\n\nStopping...")
        finally:
            await client.stop_notify(DATA_CHAR_UUID)
            print("✓ Disconnected")


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nExiting...")
