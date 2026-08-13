import React from 'react';
import { View } from 'react-native';
import { createBottomTabNavigator } from '@react-navigation/bottom-tabs';
import { Ionicons } from '@expo/vector-icons';
import { colors, border, shadow } from '../theme';
import DashboardScreen from '../screens/DashboardScreen';
import BelajarScreen from '../screens/BelajarScreen';
import LatihanScreen from '../screens/LatihanScreen';
import CodingLabScreen from '../screens/CodingLabScreen';
import TutorScreen from '../screens/TutorScreen';
import ProfileScreen from '../screens/ProfileScreen';

const Tab = createBottomTabNavigator();

const NAV_ITEMS = [
  { name: 'Dashboard', component: DashboardScreen, label: 'Beranda', icon: 'home-outline' },
  { name: 'Belajar', component: BelajarScreen, label: 'Belajar', icon: 'book-outline' },
  { name: 'Latihan', component: LatihanScreen, label: 'Latihan', icon: 'document-text-outline' },
  { name: 'CodingLab', component: CodingLabScreen, label: 'Code', icon: 'code-outline' },
  { name: 'Tutor', component: TutorScreen, label: 'NARA', icon: 'chatbubble-outline' },
  { name: 'Profile', component: ProfileScreen, label: 'Profil', icon: 'person-outline' },
];

function TabIcon({ name, focused }) {
  return (
    <Ionicons
      name={focused ? name.replace('-outline', '') : name}
      size={24}
      color={focused ? colors.blue : colors.mutedLight}
      strokeWidth={focused ? 3 : 2}
    />
  );
}

export default function AppNavigator() {
  return (
    <Tab.Navigator
      screenOptions={{
        headerShown: false,
        tabBarActiveTintColor: colors.blue,
        tabBarInactiveTintColor: colors.mutedLight,
        tabBarStyle: {
          backgroundColor: colors.white,
          borderTopWidth: border.width,
          borderTopColor: colors.black,
          height: 70,
          paddingTop: 4,
          paddingBottom: 8,
          ...shadow,
        },
        tabBarLabelStyle: { fontSize: 10, fontWeight: '700', marginTop: 2 },
        tabBarItemStyle: { paddingVertical: 0 },
      }}
    >
      {NAV_ITEMS.map((item) => (
        <Tab.Screen
          key={item.name}
          name={item.name}
          component={item.component}
          options={{
            tabBarLabel: item.label,
            tabBarIcon: ({ focused }) => <TabIcon name={item.icon} focused={focused} />,
          }}
        />
      ))}
    </Tab.Navigator>
  );
}