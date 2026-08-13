import { apiRequest } from './client';

// ——— AUTH ———
export const register = async (data) =>
  apiRequest('POST', '/auth/register', { body: data, auth: false });

export const login = async (data) =>
  apiRequest('POST', '/auth/login', { body: data, auth: false });

export const googleLogin = async (credential) =>
  apiRequest('POST', '/auth/google', { body: { credential }, auth: false });

export const me = () => apiRequest('GET', '/auth/me');

export const updateMe = (data) => apiRequest('PATCH', '/auth/me', { body: data });

export const getGoogleConfig = () =>
  apiRequest('GET', '/auth/google/config', { auth: false });

// ——— MATERIALS ———
export const getMaterials = ({ educationLevel } = {}) =>
  apiRequest('GET', '/materials', {
    query: { education_level: educationLevel },
  }).then((d) => d.items || []);

export const getMaterial = (id) => apiRequest('GET', `/materials/${id}`);

// ——— PROGRESS ———
export const getProgress = () => apiRequest('GET', '/progress/summary');

export const startProgress = (materialId) =>
  apiRequest('POST', '/progress/start', { body: { material_id: materialId } });

export const updateProgress = (materialId, data) =>
  apiRequest('PATCH', `/progress/${materialId}`, { body: data });

// ——— PRACTICE ———
export const startPractice = async ({
  educationLevel,
  difficulty,
  questionCount = 10,
} = {}) => {
  const data = await apiRequest('POST', '/practice/sessions', {
    body: {
      education_level: educationLevel,
      difficulty,
      question_count: questionCount,
    },
  });
  return { sessionId: data.session_id, questions: data.questions || [] };
};

export const submitPractice = (sessionId, answers) =>
  apiRequest('POST', `/practice/sessions/${sessionId}/submit`, {
    body: answers,
  });

export const getPracticeQuestions = async ({
  educationLevel,
  count = 10,
} = {}) => {
  const data = await apiRequest('GET', '/practice/questions', {
    query: { education_level: educationLevel, question_count: count },
  });
  return data.items || [];
};

export const checkAnswer = (questionId, answer) =>
  apiRequest('POST', `/practice/questions/${questionId}/check`, {
    body: { answer },
  });

// ——— CODING LAB ———
export const getCodingExercises = async () => {
  const data = await apiRequest('GET', '/coding-lab/exercises');
  return data.items || [];
};

export const getCodingExercise = (id) =>
  apiRequest('GET', `/coding-lab/exercises/${id}`);

export const submitCoding = (id, code) =>
  apiRequest('POST', `/coding-lab/exercises/${id}/submit`, { body: { code } });

// ——— AI TUTOR ———
export const startTutorConversation = ({ educationLevel, subject = 'informatika' }) =>
  apiRequest('POST', '/ai/tutor/conversations', {
    body: { education_level: educationLevel, subject },
  });

export const sendTutorMessage = (conversationId, content) =>
  apiRequest('POST', `/ai/tutor/conversations/${conversationId}/messages`, {
    body: { content },
  });

export const getTutorConversations = async () => {
  const data = await apiRequest('GET', '/ai/tutor/conversations');
  return data.items || [];
};

export const getTutorConversation = (id) =>
  apiRequest('GET', `/ai/tutor/conversations/${id}`);

export const searchYoutube = (q, level) =>
  apiRequest('GET', '/ai/youtube/search', { query: { q, level } });

// ——— PROGRESS ———
export const getProgressSummary = () =>
  apiRequest('GET', '/progress/summary');

// ——— DEVICES ———
export const getDevices = async () => {
  const data = await apiRequest('GET', '/devices');
  return data.items || [];
};

export const getDevice = (id) => apiRequest('GET', `/devices/${id}`);

export const initiatePairing = (deviceId) =>
  apiRequest('POST', `/devices/${deviceId}/pair`);

export const pairDevice = (deviceId, pairingCode) =>
  apiRequest('POST', `/devices/${deviceId}/pair/confirm`, {
    body: { pairing_code: pairingCode },
  });

export const sendDeviceCommand = (id, command, payload = null) =>
  apiRequest('POST', `/devices/${id}/commands`, {
    body: { command, payload },
  });