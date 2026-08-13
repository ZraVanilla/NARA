class TutorMessage {
  final int? id;
  final String role;
  final String content;
  final DateTime? createdAt;

  const TutorMessage({
    this.id,
    required this.role,
    required this.content,
    this.createdAt,
  });

  factory TutorMessage.fromJson(Map<String, dynamic> json) => TutorMessage(
        id: (json['id'] as num?)?.toInt(),
        role: json['role'] as String? ?? 'assistant',
        content: json['content'] as String? ?? '',
        createdAt: json['created_at'] != null
            ? DateTime.tryParse(json['created_at'] as String)
            : null,
      );

  bool get isUser => role == 'user';
}

class TutorConversation {
  final int id;
  final String title;
  final String? educationLevel;
  final String? subject;
  final int messageCount;

  const TutorConversation({
    required this.id,
    required this.title,
    this.educationLevel,
    this.subject,
    required this.messageCount,
  });

  factory TutorConversation.fromJson(Map<String, dynamic> json) =>
      TutorConversation(
        id: (json['id'] as num).toInt(),
        title: json['title'] as String? ?? '',
        educationLevel: json['education_level'] as String?,
        subject: json['subject'] as String?,
        messageCount: (json['message_count'] as num?)?.toInt() ?? 0,
      );
}

class YoutubeVideo {
  final String embedUrl;
  final String title;
  final String? thumbnail;

  const YoutubeVideo({
    required this.embedUrl,
    required this.title,
    this.thumbnail,
  });

  factory YoutubeVideo.fromJson(Map<String, dynamic> json) => YoutubeVideo(
        embedUrl: json['embed_url'] as String? ?? '',
        title: json['title'] as String? ?? '',
        thumbnail: json['thumbnail'] as String?,
      );
}