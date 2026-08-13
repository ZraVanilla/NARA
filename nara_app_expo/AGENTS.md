# Expo HAS CHANGED

Read the exact versioned docs at https://docs.expo.dev/versions/v54.0.0/ before writing any code.

# SDK 54 pitfall (ReadOnlyText crash)
- Project runs on Expo SDK 54 / React Native 0.81.5 / React 19.1.0 (NOT 57).
- In RN 0.81, `setUpDOM.js` registers `Text` as a GLOBAL (DOM ReadOnlyText class).
- Any file that uses JSX `<Text>` MUST import `Text` from 'react-native'. Otherwise `<Text>` resolves to the global ReadOnlyText class and React crashes with: `Render Error: Cannot call a class as a function` (GitHub facebook/react-native#54832).
- This exact bug hit `src/components/Input.jsx` (was using `<Text>` without importing it). Keep it imported in every file that renders `<Text>`.
