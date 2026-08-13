import React from 'react';
import { Text, Pressable, StyleSheet, View } from 'react-native';
import { createNativeStackNavigator } from '@react-navigation/native-stack';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border } from '../theme';
import AppNavigator from './AppNavigator';
import ProgressScreen from '../screens/ProgressScreen';
import DeviceScreen from '../screens/DeviceScreen';

const Stack = createNativeStackNavigator();

function ScreenHeader({ title, subtitle, onBack }) {
  return (
    <SafeAreaView edges={['top']} style={styles.safe}>
      <View style={styles.header}>
        <Pressable onPress={onBack} style={styles.backBtn}>
          <Text style={styles.backText}>‹</Text>
        </Pressable>
        <View style={{ flex: 1 }}>
          <Text style={styles.title}>{title}</Text>
          {subtitle ? <Text style={styles.sub}>{subtitle}</Text> : null}
        </View>
      </View>
    </SafeAreaView>
  );
}

function ProgressWithHeader({ navigation }) {
  return (
    <View style={styles.flex}>
      <ScreenHeader
        title="Progres Belajar"
        subtitle="Pantau perjalanan KKA-mu"
        onBack={() => navigation.goBack()}
      />
      <ProgressScreen />
    </View>
  );
}

function DeviceWithHeader({ navigation }) {
  return (
    <View style={styles.flex}>
      <ScreenHeader
        title="NARA Device"
        subtitle="Kelola perangkat pembelajaran fisikmu"
        onBack={() => navigation.goBack()}
      />
      <DeviceScreen />
    </View>
  );
}

export default function RootNavigator() {
  return (
    <Stack.Navigator screenOptions={{ headerShown: false }}>
      <Stack.Screen name="Tabs" component={AppNavigator} />
      <Stack.Screen name="Progress" component={ProgressWithHeader} />
      <Stack.Screen name="Device" component={DeviceWithHeader} />
    </Stack.Navigator>
  );
}

const styles = StyleSheet.create({
  safe: { backgroundColor: colors.white },
  flex: { flex: 1 },
  header: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 12,
    paddingHorizontal: 16,
    paddingBottom: 12,
    borderBottomWidth: 2,
    borderBottomColor: colors.black,
  },
  backBtn: {
    width: 40,
    height: 40,
    borderRadius: 10,
    borderWidth: border.width,
    borderColor: colors.black,
    backgroundColor: colors.white,
    alignItems: 'center',
    justifyContent: 'center',
  },
  backText: { fontSize: 28, fontWeight: '800', color: colors.black, marginTop: -2 },
  title: { fontSize: 22, fontWeight: '800', color: colors.black },
  sub: { color: colors.muted, fontWeight: '500', fontSize: 13 },
});