
import React, {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useRef,
  useState,
  ReactNode,
} from 'react';

import {
  BleManager,
  Device,
} from 'react-native-ble-plx';

import {
  Platform,
  PermissionsAndroid,
} from 'react-native';

// ============================================================
// BLE configuration
// ============================================================

const DEVICE_NAME = 'LDR-RGB';

const SERVICE_UUID =
  '19b10000-e8f2-537e-4f6c-d104768a1214';

const COLOR_CHARACTERISTIC_UUID =
  '19b10001-e8f2-537e-4f6c-d104768a1214';

const NOTIFICATION_CHARACTERISTIC_UUID =
  '19b10002-e8f2-537e-4f6c-d104768a1214';

// ============================================================
// Base64 helper
// ============================================================

function bytesToBase64(input: string): string {
  const chars =
    'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';

  const bytes = Array.from(input).map((character) =>
    character.charCodeAt(0)
  );

  let output = '';

  for (let i = 0; i < bytes.length; i += 3) {
    const a = bytes[i];
    const b = bytes[i + 1];
    const c = bytes[i + 2];

    output += chars[a >> 2];

    output += chars[
      ((a & 3) << 4) |
      (b !== undefined ? b >> 4 : 0)
    ];

    output +=
      b !== undefined
        ? chars[
            ((b & 15) << 2) |
            (c !== undefined ? c >> 6 : 0)
          ]
        : '=';

    output +=
      c !== undefined
        ? chars[c & 63]
        : '=';
  }

  return output;
}

// ============================================================
// Android BLE permissions
// ============================================================

async function requestBlePermissions(): Promise<boolean> {
  if (Platform.OS !== 'android') {
    return true;
  }

  if (Number(Platform.Version) >= 31) {
    const result = await PermissionsAndroid.requestMultiple([
      PermissionsAndroid.PERMISSIONS.BLUETOOTH_SCAN,
      PermissionsAndroid.PERMISSIONS.BLUETOOTH_CONNECT,
    ]);

    return (
      result[PermissionsAndroid.PERMISSIONS.BLUETOOTH_SCAN] ===
        PermissionsAndroid.RESULTS.GRANTED &&
      result[PermissionsAndroid.PERMISSIONS.BLUETOOTH_CONNECT] ===
        PermissionsAndroid.RESULTS.GRANTED
    );
  }

  const result = await PermissionsAndroid.request(
    PermissionsAndroid.PERMISSIONS.ACCESS_FINE_LOCATION
  );

  return result === PermissionsAndroid.RESULTS.GRANTED;
}

// ============================================================
// Context type
// ============================================================

interface BleContextType {
  foundDevice: Device | null;
  device: Device | null;

  selectedColor: string;
  setSelectedColor: (hex: string) => void;

  isScanning: boolean;
  bleStatus: string;
  bleError: string;

  scanForLdr: () => Promise<void>;
  connectToLdr: () => Promise<void>;
  disconnectFromLdr: () => Promise<void>;

  writeColor: (hex: string) => Promise<void>;
  sendNotification: () => Promise<void>;
}

const BleContext = createContext<BleContextType | undefined>(
  undefined
);

// ============================================================
// BLE Provider
// ============================================================

export function BleProvider({
  children,
}: {
  children: ReactNode;
}) {
  // One BLE manager for the entire application.
  const managerRef = useRef<BleManager | null>(null);

  if (managerRef.current === null) {
    managerRef.current = new BleManager();
  }

  const manager = managerRef.current;

  // Shared BLE state.
  const [foundDevice, setFoundDevice] =
    useState<Device | null>(null);

  const [device, setDevice] =
    useState<Device | null>(null);

  const [isScanning, setIsScanning] =
    useState(false);

  const [bleStatus, setBleStatus] =
    useState('Disconnected');

  const [bleError, setBleError] =
    useState('');

  const scanTimeoutRef =
    useRef<ReturnType<typeof setTimeout> | null>(null);

  const disconnectSubscriptionRef =
    useRef<{ remove: () => void } | null>(null);

  // Shared selected color.
  // This survives navigation between app screens.
  const [selectedColor, setSelectedColor] =
    useState('#4169E1');

  // ----------------------------------------------------------
  // Cleanup
  // ----------------------------------------------------------

  useEffect(() => {
    return () => {
      if (scanTimeoutRef.current) {
        clearTimeout(scanTimeoutRef.current);
      }

      manager.stopDeviceScan();

      disconnectSubscriptionRef.current?.remove();

      manager.destroy();
    };
  }, [manager]);

  // ----------------------------------------------------------
  // Scan for LDR-RGB
  // ----------------------------------------------------------

  const scanForLdr = useCallback(async () => {
    setBleError('');
    setFoundDevice(null);

    const permitted = await requestBlePermissions();

    if (!permitted) {
      setBleStatus('Bluetooth permissions were denied.');
      return;
    }

    try {
      const state = await manager.state();

      if (state !== 'PoweredOn') {
        setBleStatus(`Bluetooth is not ready: ${state}`);
        return;
      }

      if (scanTimeoutRef.current) {
        clearTimeout(scanTimeoutRef.current);
        scanTimeoutRef.current = null;
      }

      manager.stopDeviceScan();

      setIsScanning(true);
      setBleStatus('Scanning for LDR-RGB...');

      manager.startDeviceScan(
        null,
        { allowDuplicates: false },
        (error, scannedDevice) => {
          if (error) {
            manager.stopDeviceScan();

            if (scanTimeoutRef.current) {
              clearTimeout(scanTimeoutRef.current);
              scanTimeoutRef.current = null;
            }

            setIsScanning(false);
            setBleStatus('Scanning failed.');
            setBleError(error.message);

            return;
          }

          if (
            scannedDevice &&
            (
              scannedDevice.name === DEVICE_NAME ||
              scannedDevice.localName === DEVICE_NAME
            )
          ) {
            manager.stopDeviceScan();

            if (scanTimeoutRef.current) {
              clearTimeout(scanTimeoutRef.current);
              scanTimeoutRef.current = null;
            }

            setIsScanning(false);
            setFoundDevice(scannedDevice);

            setBleStatus(
              'LDR-RGB found! Ready to connect.'
            );
          }
        }
      );

      // Stop scanning after 12 seconds.
      scanTimeoutRef.current = setTimeout(() => {
        manager.stopDeviceScan();

        setIsScanning(false);

        setBleStatus((previous) =>
          previous === 'Scanning for LDR-RGB...'
            ? 'Device not found. Try scanning again.'
            : previous
        );

        scanTimeoutRef.current = null;
      }, 12000);

    } catch (error) {
      setIsScanning(false);
      setBleStatus('Unable to start scanning.');
      setBleError(String(error));
    }
  }, [manager]);

  // ----------------------------------------------------------
  // Connect to RP2350
  // ----------------------------------------------------------

  const connectToLdr = useCallback(async () => {
    if (!foundDevice) {
      return;
    }

    try {
      setBleError('');
      setBleStatus('Connecting to LDR-RGB...');

      const connected = await manager.connectToDevice(
        foundDevice.id
      );

      await connected.discoverAllServicesAndCharacteristics();

      disconnectSubscriptionRef.current?.remove();

      setDevice(connected);
      setFoundDevice(connected);

      setBleStatus('Connected to LDR-RGB!');

      // Detect unexpected disconnections.
      disconnectSubscriptionRef.current =
        connected.onDisconnected((error) => {
          setDevice(null);

          setBleStatus('Disconnected from LDR-RGB.');

          if (error) {
            setBleError(error.message);
          }
        });

    } catch (error) {
      setBleStatus('Connection failed.');
      setBleError(String(error));
    }
  }, [foundDevice, manager]);

  // ----------------------------------------------------------
  // Disconnect
  // ----------------------------------------------------------

  const disconnectFromLdr = useCallback(async () => {
    if (!device) {
      return;
    }

    const connectedDevice = device;

    setDevice(null);
    setBleStatus('Disconnecting...');

    try {
      await connectedDevice.cancelConnection();

      setBleStatus('Disconnected.');

    } catch (error) {
      setBleStatus('Disconnected.');
      setBleError(String(error));
    }
  }, [device]);

  // ----------------------------------------------------------
  // Send selected RGB color
  // ----------------------------------------------------------

  const writeColor = useCallback(async (hex: string) => {
    if (!device) {
      throw new Error('No BLE device is connected.');
    }

    try {
      await device.writeCharacteristicWithResponseForService(
        SERVICE_UUID,
        COLOR_CHARACTERISTIC_UUID,
        bytesToBase64(hex)
      );

      setBleError('');

    } catch (error) {
      setBleError(`BLE color write failed: ${String(error)}`);
      throw error;
    }
  }, [device]);

  // ----------------------------------------------------------
  // Trigger notification
  // ----------------------------------------------------------

  const sendNotification = useCallback(async () => {
    if (!device) {
      throw new Error('No BLE device is connected.');
    }

    try {
      // 0x01 encoded as Base64.
      // Base64 representation of one byte 0x01 is "AQ==".
      await device.writeCharacteristicWithResponseForService(
        SERVICE_UUID,
        NOTIFICATION_CHARACTERISTIC_UUID,
        'AQ=='
      );

      setBleError('');

    } catch (error) {
      setBleError(
        `Notification command failed: ${String(error)}`
      );

      throw error;
    }
  }, [device]);

  // ----------------------------------------------------------
  // Provide shared BLE state and functions
  // ----------------------------------------------------------

  return (
    <BleContext.Provider
      value={{
        foundDevice,
        device,

        selectedColor,
        setSelectedColor,

        isScanning,
        bleStatus,
        bleError,

        scanForLdr,
        connectToLdr,
        disconnectFromLdr,

        writeColor,
        sendNotification,
      }}
    >
      {children}
    </BleContext.Provider>
  );
}

// ============================================================
// Custom hook
// ============================================================

export function useBle() {
  const context = useContext(BleContext);

  if (!context) {
    throw new Error(
      'useBle must be used inside BleProvider.'
    );
  }

  return context;
}
