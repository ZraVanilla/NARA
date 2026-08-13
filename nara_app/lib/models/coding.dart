class CodingExercise {
  final int id;
  final String subject;
  final String educationLevel;
  final String title;
  final String language;
  final int points;

  const CodingExercise({
    required this.id,
    required this.subject,
    required this.educationLevel,
    required this.title,
    required this.language,
    required this.points,
  });

  factory CodingExercise.fromJson(Map<String, dynamic> json) => CodingExercise(
        id: (json['id'] as num).toInt(),
        subject: json['subject'] as String? ?? '',
        educationLevel: json['education_level'] as String? ?? '',
        title: json['title'] as String? ?? '',
        language: json['language'] as String? ?? 'python',
        points: (json['points'] as num?)?.toInt() ?? 10,
      );
}

class CodingExerciseDetail extends CodingExercise {
  final String description;
  final String starterCode;
  final String testCases;
  final int order;

  const CodingExerciseDetail({
    required super.id,
    required super.subject,
    required super.educationLevel,
    required super.title,
    required super.language,
    required super.points,
    required this.description,
    required this.starterCode,
    required this.testCases,
    required this.order,
  });

  factory CodingExerciseDetail.fromJson(Map<String, dynamic> json) =>
      CodingExerciseDetail(
        id: (json['id'] as num).toInt(),
        subject: json['subject'] as String? ?? '',
        educationLevel: json['education_level'] as String? ?? '',
        title: json['title'] as String? ?? '',
        language: json['language'] as String? ?? 'python',
        points: (json['points'] as num?)?.toInt() ?? 10,
        description: json['description'] as String? ?? '',
        starterCode: json['starter_code'] as String? ?? '',
        testCases: json['test_cases'] as String? ?? '[]',
        order: (json['order'] as num?)?.toInt() ?? 0,
      );
}

class CodingSubmission {
  final int id;
  final int exerciseId;
  final String language;
  final String result;
  final String output;
  final String errorMessage;
  final int passedCount;
  final int totalCount;
  final int executionTimeMs;
  final int pointsEarned;

  const CodingSubmission({
    required this.id,
    required this.exerciseId,
    required this.language,
    required this.result,
    required this.output,
    required this.errorMessage,
    required this.passedCount,
    required this.totalCount,
    required this.executionTimeMs,
    required this.pointsEarned,
  });

  factory CodingSubmission.fromJson(Map<String, dynamic> json) =>
      CodingSubmission(
        id: (json['id'] as num).toInt(),
        exerciseId: (json['exercise_id'] as num).toInt(),
        language: json['language'] as String? ?? '',
        result: json['result'] as String? ?? '',
        output: json['output'] as String? ?? '',
        errorMessage: json['error_message'] as String? ?? '',
        passedCount: (json['passed_count'] as num?)?.toInt() ?? 0,
        totalCount: (json['total_count'] as num?)?.toInt() ?? 0,
        executionTimeMs: (json['execution_time_ms'] as num?)?.toInt() ?? 0,
        pointsEarned: (json['points_earned'] as num?)?.toInt() ?? 0,
      );

  bool get passed => result == 'passed';
}