import React from 'react';
import { Pressable, StyleSheet, Text, View } from 'react-native';
import { colors, border, shadow } from '../theme';

export function Card({ children, style, color = colors.white }) {
  return (
    <View style={[styles.card, { backgroundColor: color }, shadow, style]}>
      {children}
    </View>
  );
}

export function Badge({ text, color = colors.blue }) {
  return (
    <View style={[styles.badge, { backgroundColor: color }]}>
      <Text style={styles.badgeText}>{text}</Text>
    </View>
  );
}

export function Pill({ text, active, onPress }) {
  return (
    <Pressable onPress={onPress}>
      <View
        style={[
          styles.pill,
          active && { backgroundColor: colors.black },
        ]}
      >
        <Text
          style={[
            styles.pillText,
            active && { color: colors.white },
          ]}
        >
          {text}
        </Text>
      </View>
    </Pressable>
  );
}

const styles = StyleSheet.create({
  card: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 16,
    padding: 20,
  },
  badge: {
    alignSelf: 'flex-start',
    paddingHorizontal: 10,
    paddingVertical: 4,
    borderRadius: 4,
    borderWidth: 1,
    borderColor: colors.black,
  },
  badgeText: {
    color: colors.white,
    fontWeight: '700',
    fontSize: 11,
  },
  pill: {
    paddingHorizontal: 16,
    paddingVertical: 8,
    borderRadius: 20,
    borderWidth: border.width,
    borderColor: colors.black,
    backgroundColor: colors.white,
  },
  pillText: {
    fontWeight: '600',
    fontSize: 14,
    color: colors.black,
  },
});