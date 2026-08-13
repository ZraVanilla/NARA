class MaterialItem {
  final int id;
  final String title;
  final String subject;
  final String educationLevel;
  final int grade;
  final String mode;
  final String? summary;
  final String? keywords;
  final int order;
  final bool isActive;

  const MaterialItem({
    required this.id,
    required this.title,
    required this.subject,
    required this.educationLevel,
    required this.grade,
    required this.mode,
    this.summary,
    this.keywords,
    required this.order,
    required this.isActive,
  });

  factory MaterialItem.fromJson(Map<String, dynamic> json) => MaterialItem(
        id: (json['id'] as num).toInt(),
        title: json['title'] as String? ?? '',
        subject: json['subject'] as String? ?? '',
        educationLevel: json['education_level'] as String? ?? '',
        grade: (json['grade'] as num?)?.toInt() ?? 0,
        mode: json['mode'] as String? ?? '',
        summary: json['summary'] as String?,
        keywords: json['keywords'] as String?,
        order: (json['order'] as num?)?.toInt() ?? 0,
        isActive: json['is_active'] as bool? ?? true,
      );
}

class MaterialDetail extends MaterialItem {
  final String content;

  const MaterialDetail({
    required super.id,
    required super.title,
    required super.subject,
    required super.educationLevel,
    required super.grade,
    required super.mode,
    super.summary,
    super.keywords,
    required super.order,
    required super.isActive,
    required this.content,
  });

  factory MaterialDetail.fromJson(Map<String, dynamic> json) => MaterialDetail(
        id: (json['id'] as num).toInt(),
        title: json['title'] as String? ?? '',
        subject: json['subject'] as String? ?? '',
        educationLevel: json['education_level'] as String? ?? '',
        grade: (json['grade'] as num?)?.toInt() ?? 0,
        mode: json['mode'] as String? ?? '',
        summary: json['summary'] as String?,
        keywords: json['keywords'] as String?,
        order: (json['order'] as num?)?.toInt() ?? 0,
        isActive: json['is_active'] as bool? ?? true,
        content: json['content'] as String? ?? '',
      );
}