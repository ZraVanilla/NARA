import '../models/coding.dart';
import '../models/device.dart';
import '../models/material.dart';
import '../models/practice.dart';
import '../models/tutor.dart';
import '../models/user.dart';
import 'api_client.dart';

class NaraApi {
  final ApiClient _api = ApiClient.instance;

  /// Auth
  Future<AuthResult> register({
    required String name,
    required String email,
    required String password,
    String? educationLevel,
    int? grade,
  }) async {
    final data = await _api.request(
      'POST',
      '/auth/register',
      body: {
        'name': name,
        'email': email,
        'password': password,
        'education_level': ?educationLevel,
        'grade': ?grade,
      },
      auth: false,
    );
    return AuthResult.fromJson(data as Map<String, dynamic>);
  }

  Future<AuthResult> login({
    required String email,
    required String password,
  }) async {
    final data = await _api.request(
      'POST',
      '/auth/login',
      body: {'email': email, 'password': password},
      auth: false,
    );
    return AuthResult.fromJson(data as Map<String, dynamic>);
  }

  Future<AuthResult> googleLogin(String credential) async {
    final data = await _api.request(
      'POST',
      '/auth/google',
      body: {'credential': credential},
      auth: false,
    );
    return AuthResult.fromJson(data as Map<String, dynamic>);
  }

  Future<AppUser> me() async {
    final data = await _api.request('GET', '/auth/me');
    return AppUser.fromJson(data as Map<String, dynamic>);
  }

  Future<AppUser> updateMe({
    String? name,
    String? educationLevel,
    int? grade,
  }) async {
    final data = await _api.request(
      'PATCH',
      '/auth/me',
      body: {
        'name': ?name,
        'education_level': ?educationLevel,
        'grade': ?grade,
      },
    );
    return AppUser.fromJson(data as Map<String, dynamic>);
  }

  /// Materials
  Future<List<MaterialItem>> getMaterials({String? educationLevel}) async {
    final data = await _api.request(
      'GET',
      '/materials',
      query: {'education_level': ?educationLevel},
    ) as Map<String, dynamic>;
    final items = data['items'] as List<dynamic>? ?? [];
    return items
        .map((e) => MaterialItem.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  Future<MaterialDetail> getMaterial(int id) async {
    final data = await _api.request('GET', '/materials/$id');
    return MaterialDetail.fromJson(data as Map<String, dynamic>);
  }

  /// Practice
  Future<({int sessionId, List<QuestionItem> questions})> startPractice({
    String? educationLevel,
    String? difficulty,
    int questionCount = 10,
  }) async {
    final data = await _api.request(
      'POST',
      '/practice/sessions',
      body: {
        'education_level': ?educationLevel,
        'difficulty': ?difficulty,
        'question_count': questionCount,
      },
    ) as Map<String, dynamic>;
    final sessionId = (data['session_id'] as num).toInt();
    final questions = (data['questions'] as List<dynamic>? ?? [])
        .map((e) => QuestionItem.fromJson(e as Map<String, dynamic>))
        .toList();
    return (sessionId: sessionId, questions: questions);
  }

  Future<PracticeSession> submitPractice(
    int sessionId,
    List<({int questionId, String answer})> answers,
  ) async {
    final data = await _api.request(
      'POST',
      '/practice/sessions/$sessionId/submit',
      body: answers
          .map((a) => {'question_id': a.questionId, 'answer': a.answer})
          .toList(),
    );
    return PracticeSession.fromJson(data as Map<String, dynamic>);
  }

  Future<List<QuestionItem>> getPracticeQuestions({
    String? educationLevel,
    int count = 10,
  }) async {
    final data = await _api.request(
      'GET',
      '/practice/questions',
      query: {
        'education_level': ?educationLevel,
        'question_count': count,
      },
    ) as Map<String, dynamic>;
    return (data['items'] as List<dynamic>? ?? [])
        .map((e) => QuestionItem.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  /// Coding Lab
  Future<List<CodingExercise>> getCodingExercises() async {
    final data = await _api.request('GET', '/coding-lab/exercises')
        as Map<String, dynamic>;
    return (data['items'] as List<dynamic>? ?? [])
        .map((e) => CodingExercise.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  Future<CodingExerciseDetail> getCodingExercise(int id) async {
    final data = await _api.request('GET', '/coding-lab/exercises/$id');
    return CodingExerciseDetail.fromJson(data as Map<String, dynamic>);
  }

  Future<CodingSubmission> submitCoding(int id, String code) async {
    final data = await _api.request(
      'POST',
      '/coding-lab/exercises/$id/submit',
      body: {'code': code},
    );
    return CodingSubmission.fromJson(data as Map<String, dynamic>);
  }

  /// AI Tutor
  Future<TutorMessage> startTutorConversation({
    required String educationLevel,
    String subject = 'informatika',
  }) async {
    final data = await _api.request(
      'POST',
      '/ai/tutor/conversations',
      body: {'education_level': educationLevel, 'subject': subject},
    );
    return TutorMessage.fromJson(data as Map<String, dynamic>);
  }

  Future<TutorMessage> sendTutorMessage(int conversationId, String content) async {
    final data = await _api.request(
      'POST',
      '/ai/tutor/conversations/$conversationId/messages',
      body: {'content': content},
    );
    return TutorMessage.fromJson(data as Map<String, dynamic>);
  }

  Future<List<TutorConversation>> getTutorConversations() async {
    final data = await _api.request('GET', '/ai/tutor/conversations')
        as Map<String, dynamic>;
    return (data['items'] as List<dynamic>? ?? [])
        .map((e) => TutorConversation.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  Future<({int id, String title, List<TutorMessage> messages})>
      getTutorConversation(int id) async {
    final data = await _api.request('GET', '/ai/tutor/conversations/$id')
        as Map<String, dynamic>;
    final messages = (data['messages'] as List<dynamic>? ?? [])
        .map((e) => TutorMessage.fromJson(e as Map<String, dynamic>))
        .toList();
    return (
      id: (data['id'] as num).toInt(),
      title: data['title'] as String? ?? '',
      messages: messages,
    );
  }

  Future<List<YoutubeVideo>> searchYoutube(String query, String level) async {
    final data = await _api.request(
      'GET',
      '/ai/youtube/search',
      query: {'q': query, 'level': level},
    ) as Map<String, dynamic>;
    return (data['items'] as List<dynamic>? ?? [])
        .map((e) => YoutubeVideo.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  /// Progress
  Future<ProgressSummary> getProgressSummary() async {
    final data = await _api.request('GET', '/progress/summary');
    return ProgressSummary.fromJson(data as Map<String, dynamic>);
  }

  /// Devices
  Future<List<Device>> getDevices() async {
    final data = await _api.request('GET', '/devices') as Map<String, dynamic>;
    return (data['items'] as List<dynamic>? ?? [])
        .map((e) => Device.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  Future<Device> getDevice(int id) async {
    final data = await _api.request('GET', '/devices/$id');
    return Device.fromJson(data as Map<String, dynamic>);
  }

  Future<void> sendDeviceCommand(
    int id,
    String command, {
    Map<String, dynamic>? payload,
  }) async {
    await _api.request(
      'POST',
      '/devices/$id/commands',
      body: {'command': command, 'payload': ?payload},
    );
  }
}