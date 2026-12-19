export interface User {
  id: number;
  name: string;
  email: string;
  role: string;
  education_level: string | null;
  grade: number | null;
  is_active: boolean;
}

export interface TokenPairResponse {
  access_token: string;
  refresh_token: string;
  token_type: string;
  user?: User | null;
}

export interface PersonalAccessToken {
  id: number;
  name: string;
  prefix: string;
  created_at: string;
  last_used_at: string | null;
  expires_at: string | null;
}

export interface PersonalAccessTokenCreated {
  id: number;
  name: string;
  token: string;
  prefix: string;
  created_at: string;
}

export interface Device {
  id: number;
  device_id: string;
  name: string;
  status: string;
  mode: string;
  firmware_version: string | null;
  ip_address: string | null;
  last_seen: string | null;
  is_active: boolean;
  is_paired: boolean;
  created_at: string;
}

export interface DeviceListResponse {
  total: number;
  items: Device[];
}

export interface DeviceCommandResponse {
  id: number;
  device_id: number;
  command: string;
  payload: Record<string, unknown> | null;
  status: string;
  response: Record<string, unknown> | null;
  created_at: string;
  completed_at: string | null;
}

export interface MaterialItem {
  id: number;
  title: string;
  subject: string;
  education_level: string;
  grade: number;
  mode: string;
  summary: string | null;
  keywords: string | null;
  order: number;
  is_active: boolean;
  created_at: string;
  updated_at: string;
}

export interface MaterialDetail extends MaterialItem {
  content: string;
}

export interface StudyFlashcard {
  front: string;
  back: string;
  tag: string;
}

export interface StudyTrueFalseCard {
  statement: string;
  is_true: boolean;
  explanation: string;
}

export interface StudyClozeCard {
  sentence_before: string;
  sentence_after: string;
  answer: string;
  options: string[];
  explanation: string;
}

export interface MaterialStudyKit {
  material_id: number;
  title: string;
  education_level: string;
  audio_script: string;
  flashcards: StudyFlashcard[];
  true_false_cards: StudyTrueFalseCard[];
  cloze_cards: StudyClozeCard[];
}

export interface MaterialListResponse {
  total: number;
  page: number;
  page_size: number;
  items: MaterialItem[];
}

export interface ProgressItem {
  id: number;
  material_id: number;
  material_title: string | null;
  completed: boolean;
  score: number | null;
  attempts: number;
  completed_at: string | null;
  created_at: string;
  updated_at: string;
}

export interface BadgeItem {
  id: string;
  title: string;
  description: string;
  unlocked: boolean;
}

export interface ProgressSummary {
  total_materials: number;
  completed: number;
  average_score: number | null;
  by_subject: Record<string, { completed: number; total: number; avg_score?: number | null }>;
  streak: number;
  xp?: number;
  level?: number;
  next_level_xp?: number;
  rank_title?: string;
  badges?: BadgeItem[];
}

export interface LeaderboardEntry {
  rank: number;
  user_id: number;
  name: string;
  education_level: string | null;
  xp: number;
  level: number;
  is_me: boolean;
}

export interface FirmwareInfo {
  version: string;
  filename?: string;
  download_url: string;
  sha256?: string;
  changelog?: string;
  available?: boolean;
}

export interface SystemHealth {
  status: string;
  env: string;
  checked_at: string;
  services: {
    database: { ok: boolean; latency_ms: number | null };
    redis: { ok: boolean; latency_ms: number | null };
    mqtt: { ok: boolean; host: string; port: number };
  };
  ai: {
    provider: string;
    model: string;
    primary_key_count: number;
    fallback_configured: boolean;
  };
  storage: {
    tts_cache_files: number;
    tts_cache_mb: number;
  };
  stats: {
    users: number;
    materials: number;
    questions: number;
    devices_total: number;
    devices_online: number;
  };
}

export interface QuestionItem {
  id: number;
  material_id: number;
  question_type: string;
  difficulty: string;
  question_text: string;
  options: Record<string, string> | null;
  points: number;
  order: number;
}

export interface PracticeSessionStartResponse {
  session_id: number;
  questions: QuestionItem[];
}

export interface PracticeAnswerResult {
  question_id: number;
  user_answer: string;
  is_correct: boolean;
  points_earned: number;
  correct_answer: string;
  explanation?: string | null;
}

export interface PracticeSessionResult {
  session_id: number;
  material_id: number | null;
  total_questions: number;
  correct_count: number;
  total_score: number;
  max_score: number;
  percentage: number;
  completed: boolean;
  answers: PracticeAnswerResult[];
  created_at: string;
  completed_at: string | null;
}

export interface PracticeSessionListItem {
  id: number;
  material_id: number | null;
  education_level: string | null;
  subject: string | null;
  total_questions: number;
  correct_count: number;
  percentage: number;
  completed: boolean;
  created_at: string;
  completed_at: string | null;
}

export interface YouTubeVideo {
  video_id?: string;
  id?: string;
  title: string;
  channel?: string;
  url?: string;
  embed_url?: string;
  thumbnail?: string;
}

export interface ExerciseItem {
  id: number;
  subject: string;
  education_level: string;
  title: string;
  language: string;
  points: number;
  description: string;
  starter_code: string;
  test_cases: string;
}

export interface SubmissionOut {
  id: number;
  exercise_id: number;
  language: string;
  result: string;
  output: string;
  error_message: string;
  passed_count: number;
  total_count: number;
  execution_time_ms: number;
  points_earned: number;
  submitted_at: string;
}

export interface ConversationListItem {
  id: number;
  title: string;
  education_level: string | null;
  subject: string | null;
  message_count: number;
  created_at: string;
  updated_at: string;
}

export interface ChatMessage {
  role: 'user' | 'assistant' | 'system';
  content: string;
  created_at?: string;
}

export interface ConversationDetail {
  id: number;
  title: string;
  education_level: string | null;
  subject: string | null;
  messages: ChatMessage[];
  created_at: string;
  updated_at: string;
}

export interface TutorResponse {
  conversation_id: number;
  role: string;
  content: string;
  tokens: number | null;
  created_at: string;
}

export interface VoiceOption {
  id: string;
  name: string;
  provider?: string;
  lang?: string;
  gender?: string;
}

export type DashboardTab =
  | 'overview'
  | 'devices'
  | 'belajar'
  | 'latihan'
  | 'coding'
  | 'tutor'
  | 'settings';

export interface BookCatalogItem {
  id: string;
  title: string;
  label: string;
  kind: 'buku_siswa' | 'modul_bimtek_guru';
  publisher: string;
  year: number;
  levels: string[];
  source_url: string | null;
}
