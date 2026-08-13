class QuestionItem {
  final int id;
  final int? materialId;
  final String questionType;
  final String difficulty;
  final String questionText;
  final Map<String, dynamic>? options;
  final int points;
  final int order;

  const QuestionItem({
    required this.id,
    this.materialId,
    required this.questionType,
    required this.difficulty,
    required this.questionText,
    this.options,
    required this.points,
    required this.order,
  });

  factory QuestionItem.fromJson(Map<String, dynamic> json) => QuestionItem(
        id: (json['id'] as num).toInt(),
        materialId: (json['material_id'] as num?)?.toInt(),
        questionType: json['question_type'] as String? ?? 'multiple_choice',
        difficulty: json['difficulty'] as String? ?? '',
        questionText: json['question_text'] as String? ?? '',
        options: json['options'] as Map<String, dynamic>?,
        points: (json['points'] as num?)?.toInt() ?? 10,
        order: (json['order'] as num?)?.toInt() ?? 0,
      );

  List<String> get optionKeys {
    if (options == null) return [];
    final keys = options!.keys.toList()..sort();
    return keys;
  }
}

class AnswerExplanation {
  final int questionId;
  final String userAnswer;
  final bool isCorrect;
  final int pointsEarned;
  final String correctAnswer;
  final String? explanation;

  const AnswerExplanation({
    required this.questionId,
    required this.userAnswer,
    required this.isCorrect,
    required this.pointsEarned,
    required this.correctAnswer,
    this.explanation,
  });

  factory AnswerExplanation.fromJson(Map<String, dynamic> json) =>
      AnswerExplanation(
        questionId: (json['question_id'] as num).toInt(),
        userAnswer: json['user_answer'] as String? ?? '',
        isCorrect: json['is_correct'] as bool? ?? false,
        pointsEarned: (json['points_earned'] as num?)?.toInt() ?? 0,
        correctAnswer: json['correct_answer'] as String? ?? '',
        explanation: json['explanation'] as String?,
      );
}

class PracticeSession {
  final int sessionId;
  final int totalQuestions;
  final int correctCount;
  final int totalScore;
  final int maxScore;
  final double percentage;
  final bool completed;
  final List<AnswerExplanation> answers;

  const PracticeSession({
    required this.sessionId,
    required this.totalQuestions,
    required this.correctCount,
    required this.totalScore,
    required this.maxScore,
    required this.percentage,
    required this.completed,
    required this.answers,
  });

  factory PracticeSession.fromJson(Map<String, dynamic> json) => PracticeSession(
        sessionId: (json['session_id'] as num).toInt(),
        totalQuestions: (json['total_questions'] as num?)?.toInt() ?? 0,
        correctCount: (json['correct_count'] as num?)?.toInt() ?? 0,
        totalScore: (json['total_score'] as num?)?.toInt() ?? 0,
        maxScore: (json['max_score'] as num?)?.toInt() ?? 0,
        percentage: (json['percentage'] as num?)?.toDouble() ?? 0,
        completed: json['completed'] as bool? ?? false,
        answers: (json['answers'] as List<dynamic>? ?? [])
            .map((e) => AnswerExplanation.fromJson(e as Map<String, dynamic>))
            .toList(),
      );
}