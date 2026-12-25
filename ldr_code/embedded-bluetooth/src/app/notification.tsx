
import React, { useState } from 'react';

import {
  View,
  Text,
  Pressable,
  StyleSheet,
  ActivityIndicator,
} from 'react-native';

import { SafeAreaView } from 'react-native-safe-area-context';
import { useRouter } from 'expo-router';

import { useBle } from '@/context/BleContext';

export default function Notification() {
  const router = useRouter();

  const {
    foundDevice,
    device,

    isScanning,
    bleStatus,
    bleError,

    scanForLdr,
    connectToLdr,
    sendNotification,
  } = useBle();

  const [isSending, setIsSending] = useState(false);
  const [feedback, setFeedback] = useState('');

  // ----------------------------------------------------------
  // Send notification command
  // ----------------------------------------------------------

  async function handleNotification() {
    if (!device || isSending) {
      return;
    }

    setIsSending(true);
    setFeedback('');

    try {
      await sendNotification();

      setFeedback(
        'Notification command sent successfully!'
      );

    } catch (error) {
      setFeedback(
        `Unable to send notification: ${String(error)}`
      );

    } finally {
      setIsSending(false);
    }
  }

  // ----------------------------------------------------------
  // UI
  // ----------------------------------------------------------

  return (
    <SafeAreaView style={styles.safe}>
      <View style={styles.container}>

        <Text style={styles.title}>
          Notification
        </Text>

        <Text style={styles.description}>
          Trigger a short visual and vibration notification
          using your LDR device.
        </Text>

        {/* Bluetooth connection panel */}

        <View style={styles.connectionPanel}>
          <Text style={styles.panelTitle}>
            Bluetooth Connection
          </Text>

          <Text style={styles.status}>
            {bleStatus}
          </Text>

          {!device && (
            <Pressable
              style={[
                styles.secondaryButton,
                isScanning && styles.disabledButton,
              ]}
              onPress={scanForLdr}
              disabled={isScanning}
            >
              <Text style={styles.secondaryButtonText}>
                {isScanning
                  ? 'Scanning...'
                  : 'Scan for LDR-RGB'}
              </Text>
            </Pressable>
          )}

          {foundDevice && !device && (
            <Pressable
              style={styles.secondaryButton}
              onPress={connectToLdr}
            >
              <Text style={styles.secondaryButtonText}>
                Connect to LDR-RGB
              </Text>
            </Pressable>
          )}

          {bleError !== '' && (
            <Text style={styles.error}>
              {bleError}
            </Text>
          )}
        </View>

        {/* Notification information */}

        <View style={styles.notificationPanel}>
          <Text style={styles.panelTitle}>
            Notification Behavior
          </Text>

          <View style={styles.detailRow}>
            <Text style={styles.detailLabel}>
              Duration
            </Text>

            <Text style={styles.detailValue}>
              3 seconds
            </Text>
          </View>

          <View style={styles.detailRow}>
            <Text style={styles.detailLabel}>
              LED
            </Text>

            <Text style={styles.detailValue}>
              Selected color, blinking
            </Text>
          </View>

          <View style={styles.detailRow}>
            <Text style={styles.detailLabel}>
              Motor
            </Text>

            <Text style={styles.detailValue}>
              Continuous vibration
            </Text>
          </View>
        </View>

        {/* Notification trigger */}

        <Pressable
          style={[
            styles.triggerButton,
            (!device || isSending) && styles.disabledButton,
          ]}
          onPress={handleNotification}
          disabled={!device || isSending}
        >
          {isSending ? (
            <ActivityIndicator color="#FFFFFF" />
          ) : (
            <Text style={styles.triggerButtonText}>
              Send Notification
            </Text>
          )}
        </Pressable>

        {!device && (
          <Text style={styles.helperText}>
            Connect to LDR-RGB before sending a notification.
          </Text>
        )}

        {feedback !== '' && (
          <Text style={styles.feedback}>
            {feedback}
          </Text>
        )}

        {/* Return to color picker */}

        <Pressable
          style={styles.backButton}
          onPress={() => router.replace('/color')}
        >
          <Text style={styles.backButtonText}>
            Back to Color Picker
          </Text>
        </Pressable>

      </View>
    </SafeAreaView>
  );
}

// ============================================================
// Styles
// ============================================================

const styles = StyleSheet.create({
  safe: {
    flex: 1,
    backgroundColor: '#FFFFFF',
  },

  container: {
    flex: 1,
    alignItems: 'center',
    paddingHorizontal: 20,
    paddingTop: 30,
  },

  title: {
    fontSize: 25,
    fontWeight: '700',
    marginBottom: 10,
  },

  description: {
    fontSize: 14,
    color: '#666666',
    textAlign: 'center',
    lineHeight: 21,
    marginBottom: 25,
    maxWidth: 300,
  },

  connectionPanel: {
    width: '100%',
    maxWidth: 340,
    padding: 16,
    borderWidth: 1,
    borderColor: '#CCCCCC',
    borderRadius: 10,
    backgroundColor: '#F8F8F8',
    marginBottom: 20,
  },

  panelTitle: {
    fontSize: 17,
    fontWeight: '700',
    marginBottom: 12,
    color: '#222222',
  },

  status: {
    fontSize: 14,
    color: '#444444',
    marginBottom: 10,
  },

  secondaryButton: {
    backgroundColor: '#2457C5',
    paddingVertical: 11,
    paddingHorizontal: 14,
    borderRadius: 7,
    alignItems: 'center',
    marginTop: 8,
  },

  secondaryButtonText: {
    color: '#FFFFFF',
    fontWeight: '600',
    fontSize: 14,
  },

  notificationPanel: {
    width: '100%',
    maxWidth: 340,
    padding: 16,
    borderWidth: 1,
    borderColor: '#CCCCCC',
    borderRadius: 10,
    marginBottom: 25,
  },

  detailRow: {
    flexDirection: 'row',
    justifyContent: 'space-between',
    paddingVertical: 9,
    borderBottomWidth: 1,
    borderBottomColor: '#EEEEEE',
  },

  detailLabel: {
    fontSize: 14,
    color: '#666666',
  },

  detailValue: {
    fontSize: 14,
    fontWeight: '600',
    color: '#222222',
  },

  triggerButton: {
    width: '100%',
    maxWidth: 340,
    backgroundColor: '#2457C5',
    paddingVertical: 17,
    borderRadius: 10,
    alignItems: 'center',
  },

  triggerButtonText: {
    color: '#FFFFFF',
    fontSize: 17,
    fontWeight: '700',
  },

  disabledButton: {
    backgroundColor: '#888888',
  },

  helperText: {
    fontSize: 12,
    color: '#777777',
    marginTop: 10,
    textAlign: 'center',
  },

  feedback: {
    fontSize: 13,
    color: '#16803C',
    marginTop: 14,
    textAlign: 'center',
  },

  error: {
    fontSize: 12,
    color: '#B3261E',
    marginTop: 8,
  },

  backButton: {
    marginTop: 30,
    paddingVertical: 12,
  },

  backButtonText: {
    color: '#2457C5',
    fontSize: 14,
    fontWeight: '600',
  },
});
