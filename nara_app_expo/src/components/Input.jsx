import React from 'react';
import { StyleSheet, Text, TextInput, View } from 'react-native';
import { colors, border } from '../theme';

export function Input({
  label,
  value,
  onChangeText,
  placeholder,
  secureTextEntry,
  keyboardType,
  multiline,
  autoCapitalize,
  style,
  containerStyle,
}) {
  return (
    <View style={[styles.container, containerStyle]}>
      {label ? <Text style={styles.label}>{label}</Text> : null}
      <TextInput
        value={value}
        onChangeText={onChangeText}
        placeholder={placeholder}
        placeholderTextColor={colors.mutedLight}
        secureTextEntry={secureTextEntry}
        keyboardType={keyboardType}
        multiline={multiline}
        autoCapitalize={autoCapitalize ?? 'none'}
        style={[styles.input, multiline && styles.multiline, style]}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  container: { marginBottom: 16 },
  label: {
    marginBottom: 6,
    fontWeight: '600',
    fontSize: 14,
    color: colors.black,
  },
  input: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: border.radius,
    paddingVertical: 14,
    paddingHorizontal: 16,
    fontSize: 15,
    color: colors.black,
    backgroundColor: colors.white,
  },
  multiline: {
    minHeight: 120,
    textAlignVertical: 'top',
  },
});