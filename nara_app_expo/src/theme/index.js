// NarasiAi design system — meniru website NARA (flat design, no gradient).
// Colors: White #FFFFFF | Blue #4D7CFE | Pink #FF6B9D | Black #111111

export const colors = {
  blue: '#4D7CFE',
  pink: '#FF6B9D',
  black: '#111111',
  white: '#FFFFFF',
  muted: 'rgba(17,17,17,0.6)',
  mutedLight: 'rgba(17,17,17,0.4)',
  bg: '#FFFFFF',
  green: '#22C55E',
  red: '#EF4444',
};

export const border = {
  width: 2,
  color: colors.black,
  radius: 12,
};

export const shadow = {
  shadowColor: colors.black,
  shadowOffset: { width: 4, height: 4 },
  shadowOpacity: 1,
  shadowRadius: 0,
  elevation: 4,
};

export const shadowSm = {
  shadowColor: colors.black,
  shadowOffset: { width: 2, height: 2 },
  shadowOpacity: 1,
  shadowRadius: 0,
  elevation: 2,
};

export const typography = {
  h1: { fontSize: 32, fontWeight: '800', color: colors.black, letterSpacing: -0.5 },
  h2: { fontSize: 24, fontWeight: '800', color: colors.black },
  h3: { fontSize: 18, fontWeight: '700', color: colors.black },
  h4: { fontSize: 16, fontWeight: '700', color: colors.black },
  body: { fontSize: 15, color: colors.black },
  muted: { fontSize: 14, color: colors.muted },
  small: { fontSize: 12, color: colors.muted },
};

export default {
  colors,
  border,
  shadow,
  shadowSm,
  typography,
};
