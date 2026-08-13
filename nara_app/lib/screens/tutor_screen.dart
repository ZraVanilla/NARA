import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../api/api_client.dart';
import '../api/nara_api.dart';
import '../models/tutor.dart';
import '../state/auth_state.dart';
import '../theme.dart';

class TutorScreen extends StatefulWidget {
  const TutorScreen({super.key});

  @override
  State<TutorScreen> createState() => _TutorScreenState();
}

class _TutorScreenState extends State<TutorScreen> {
  final NaraApi _api = NaraApi();
  final TextEditingController _input = TextEditingController();
  final ScrollController _scroll = ScrollController();

  List<TutorMessage> _messages = [];
  int? _conversationId;
  bool _sending = false;

  @override
  void dispose() {
    _input.dispose();
    _scroll.dispose();
    super.dispose();
  }

  Future<void> _start() async {
    final user = context.read<AuthState>().user;
    setState(() {
      _sending = true;
      _messages = [];
    });
    try {
      final reply = await _api.startTutorConversation(
        educationLevel: user?.educationLevel ?? 'SD',
      );
      if (!mounted) return;
      setState(() {
        _conversationId = reply.id;
        _messages = [reply];
        _sending = false;
      });
      _scrollToBottom();
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() => _sending = false);
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    }
  }

  Future<void> _send() async {
    final text = _input.text.trim();
    if (text.isEmpty || _conversationId == null || _sending) return;
    _input.clear();
    setState(() {
      _messages = [
        ..._messages,
        TutorMessage(role: 'user', content: text),
      ];
      _sending = true;
    });
    _scrollToBottom();
    try {
      final reply = await _api.sendTutorMessage(_conversationId!, text);
      if (!mounted) return;
      setState(() {
        _messages = [..._messages, reply];
        _sending = false;
      });
      _scrollToBottom();
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() {
        _messages = [
          ..._messages,
          TutorMessage(role: 'assistant', content: 'Error: ${e.message}'),
        ];
        _sending = false;
      });
      _scrollToBottom();
    }
  }

  void _scrollToBottom() {
    WidgetsBinding.instance.addPostFrameCallback((_) {
      if (_scroll.hasClients) {
        _scroll.animateTo(
          _scroll.position.maxScrollExtent,
          duration: const Duration(milliseconds: 300),
          curve: Curves.easeOut,
        );
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('AI Tutor')),
      body: Column(
        children: [
          Expanded(
            child: _messages.isEmpty
                ? _welcomeView()
                : ListView.builder(
                    controller: _scroll,
                    padding: const EdgeInsets.all(16),
                    itemCount: _messages.length,
                    itemBuilder: (context, i) => _bubble(_messages[i]),
                  ),
          ),
          if (_messages.isNotEmpty) _inputBar(),
        ],
      ),
    );
  }

  Widget _welcomeView() {
    return Center(
      child: Padding(
        padding: const EdgeInsets.all(24),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            Container(
              width: 84,
              height: 84,
              decoration: BoxDecoration(
                color: NaraColors.blue.withValues(alpha: .12),
                shape: BoxShape.circle,
              ),
              child: const Icon(
                Icons.smart_toy_outlined,
                size: 44,
                color: NaraColors.blue,
              ),
            ),
            const SizedBox(height: 20),
            const Text(
              'AI Tutor NARA',
              style: TextStyle(
                fontSize: 22,
                fontWeight: FontWeight.w800,
                color: NaraColors.black,
              ),
            ),
            const SizedBox(height: 8),
            const Text(
              'Tanya apa saja tentang informatika dan koding. Tutor akan menjawab dengan bahasa yang santai.',
              textAlign: TextAlign.center,
              style: TextStyle(color: NaraColors.muted, height: 1.5),
            ),
            const SizedBox(height: 24),
            FilledButton(
              onPressed: _sending ? null : _start,
              child: _sending
                  ? const SizedBox(
                      width: 22,
                      height: 22,
                      child: CircularProgressIndicator(
                        strokeWidth: 2.5,
                        color: NaraColors.white,
                      ),
                    )
                  : const Text('Mulai Percakapan'),
            ),
          ],
        ),
      ),
    );
  }

  Widget _bubble(TutorMessage m) {
    final isUser = m.isUser;
    return Align(
      alignment: isUser ? Alignment.centerRight : Alignment.centerLeft,
      child: Container(
        margin: const EdgeInsets.only(bottom: 10),
        padding: const EdgeInsets.all(14),
        constraints: BoxConstraints(
          maxWidth: MediaQuery.of(context).size.width * .78,
        ),
        decoration: BoxDecoration(
          color: isUser ? NaraColors.blue : NaraColors.white,
          borderRadius: BorderRadius.only(
            topLeft: const Radius.circular(14),
            topRight: const Radius.circular(14),
            bottomLeft: Radius.circular(isUser ? 14 : 2),
            bottomRight: Radius.circular(isUser ? 2 : 14),
          ),
          border: Border.all(
            color: isUser ? NaraColors.blue : NaraColors.black,
            width: 1.2,
          ),
        ),
        child: Text(
          m.content,
          style: TextStyle(
            color: isUser ? NaraColors.white : NaraColors.black,
            fontSize: 14,
            height: 1.5,
          ),
        ),
      ),
    );
  }

  Widget _inputBar() {
    return SafeArea(
      child: Container(
        padding: const EdgeInsets.all(12),
        decoration: const BoxDecoration(
          color: NaraColors.white,
          border: Border(top: BorderSide(color: Color(0xFFE5E7EB))),
        ),
        child: Row(
          children: [
            Expanded(
              child: TextField(
                controller: _input,
                textInputAction: TextInputAction.send,
                onSubmitted: (_) => _send(),
                decoration: const InputDecoration(
                  hintText: 'Tulis pertanyaanmu...',
                  isDense: true,
                  contentPadding:
                      EdgeInsets.symmetric(horizontal: 16, vertical: 12),
                ),
              ),
            ),
            const SizedBox(width: 8),
            IconButton.filled(
              onPressed: _sending ? null : _send,
              icon: _sending
                  ? const SizedBox(
                      width: 20,
                      height: 20,
                      child: CircularProgressIndicator(
                        strokeWidth: 2,
                        color: NaraColors.white,
                      ),
                    )
                  : const Icon(Icons.send, color: NaraColors.white),
              style: IconButton.styleFrom(
                backgroundColor: NaraColors.blue,
              ),
            ),
          ],
        ),
      ),
    );
  }
}