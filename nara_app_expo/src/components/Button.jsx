import React from 'react';
import { Pressable, StyleSheet, Text } from 'react-native';
import { colors, shadow, border } from '../theme';

export function Button({
  title,
  onPress,
  variant = 'primary',
  disabled,
  loading,
  style,
  textStyle,
}) {
  const bg =
    variant === 'pink'
      ? colors.pink
      : variant === 'black'
        ? colors.black
        : variant === 'white'
          ? colors.white
          : colors.blue;
  const fg =
    variant === 'white' ? colors.black : colors.white;

  return (
    <Pressable
      onPress={onPress}
      disabled={disabled || loading}
      style={({ pressed }) => [
        styles.base,
        { backgroundColor: bg },
        variant !== 'white' && shadow,
        (pressed || disabled) && styles.pressed,
        style,
      ]}
    >
      {loading ? (
        <Text style={[styles.label, { color: fg }, textStyle]}>⏳</Text>
      ) : (
        <Text style={[styles.label, { color: fg }, textStyle]}>{title}</Text>
      )}
    </Pressable>
  );
}

const styles = StyleSheet.create({
  base: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: border.radius,
    paddingVertical: 14,
    paddingHorizontal: 24,
    alignItems: 'center',
    justifyContent: 'center',
    minHeight: 48,
  },
  label: {
    fontSize: 15,
    fontWeight: '800',
  },
  pressed: {
    opacity: 0.6,
    transform: [{ translateX: 2 }, { translateY: 2 }],
    elevation: 0,
    shadowOpacity: 0,
  },
});