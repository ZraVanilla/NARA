import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../api/api_client.dart';
import '../api/nara_api.dart';
import '../models/practice.dart';
import '../state/auth_state.dart';
import '../theme.dart';

class LatihanScreen extends StatefulWidget {
  const LatihanScreen({super.key});

  @override
  State<LatihanScreen> createState() => _LatihanScreenState();
}

class _LatihanScreenState extends State<LatihanScreen> {
  final NaraApi _api = NaraApi();
  final Map<int, String> _answers = {};

  bool _loading = false;
  bool _started = false;
  int _sessionId = 0;
  List<QuestionItem> _questions = [];
  int _currentIndex = 0;
  PracticeSession? _result;

  Future<void> _start() async {
    final user = context.read<AuthState>().user;
    setState(() {
      _loading = true;
      _answers.clear();
    });
    try {
      final result = await _api.startPractice(
        educationLevel: user?.educationLevel,
        questionCount: 10,
      );
      if (!mounted) return;
      setState(() {
        _sessionId = result.sessionId;
        _questions = result.questions;
        _currentIndex = 0;
        _result = null;
        _started = true;
        _loading = false;
      });
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() => _loading = false);
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    }
  }

  Future<void> _submitAll() async {
    if (_answers.length < _questions.length) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(
          content: Text(
            'Jawab semua soal dulu (${_answers.length}/${_questions.length})',
          ),
          backgroundColor: NaraColors.amber,
        ),
      );
      return;
    }
    setState(() => _loading = true);
    try {
      final answers = _questions
          .map((q) => (
                questionId: q.id,
                answer: _answers[q.id] ?? '',
              ))
          .toList();
      final result = await _api.submitPractice(_sessionId, answers);
      if (!mounted) return;
      setState(() {
        _result = result;
        _loading = false;
      });
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() => _loading = false);
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    }
  }

  void _next() {
    if (_currentIndex < _questions.length - 1) {
      setState(() => _currentIndex++);
    } else {
      _submitAll();
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Latihan')),
      body: _buildBody(),
    );
  }

  Widget _buildBody() {
    if (_loading && !_started) {
      return const Center(child: CircularProgressIndicator());
    }
    if (!_started) {
      return _startView();
    }
    if (_result != null) {
      return _resultView(_result!);
    }
    return _questionView();
  }

  Widget _startView() {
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
                color: NaraColors.pink.withValues(alpha: .15),
                shape: BoxShape.circle,
              ),
              child: const Icon(
                Icons.quiz_outlined,
                size: 44,
                color: NaraColors.pink,
              ),
            ),
            const SizedBox(height: 20),
            const Text(
              'Siap berlatih?',
              style: TextStyle(
                fontSize: 22,
                fontWeight: FontWeight.w800,
                color: NaraColors.black,
              ),
            ),
            const SizedBox(height: 8),
            const Text(
              '10 soal pilihan ganda untuk menguji pemahamanmu.',
              textAlign: TextAlign.center,
              style: TextStyle(color: NaraColors.muted),
            ),
            const SizedBox(height: 24),
            FilledButton(
              onPressed: _loading ? null : _start,
              child: _loading
                  ? const SizedBox(
                      width: 22,
                      height: 22,
                      child: CircularProgressIndicator(
                        strokeWidth: 2.5,
                        color: NaraColors.white,
                      ),
                    )
                  : const Text('Mulai Latihan'),
            ),
          ],
        ),
      ),
    );
  }

  Widget _questionView() {
    final q = _questions[_currentIndex];
    final optionKeys = q.optionKeys;
    return Column(
      children: [
        Container(
          padding: const EdgeInsets.all(16),
          color: NaraColors.blue,
          child: Row(
            children: [
              Text(
                'Soal ${_currentIndex + 1}/${_questions.length}',
                style: const TextStyle(
                  color: NaraColors.white,
                  fontWeight: FontWeight.w800,
                  fontSize: 15,
                ),
              ),
              const Spacer(),
              IconButton(
                icon: const Icon(Icons.arrow_back, color: NaraColors.white),
                onPressed: _currentIndex > 0
                    ? () => setState(() => _currentIndex--)
                    : null,
              ),
            ],
          ),
        ),
        Expanded(
          child: SingleChildScrollView(
            padding: const EdgeInsets.all(20),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  q.questionText,
                  style: const TextStyle(
                    fontSize: 17,
                    fontWeight: FontWeight.w600,
                    height: 1.5,
                    color: NaraColors.black,
                  ),
                ),
                const SizedBox(height: 20),
                if (optionKeys.isEmpty)
                  const Text(
                    'Jawaban esai/singkat',
                    style: TextStyle(color: NaraColors.muted),
                  )
                else
                  ...optionKeys.map((key) => _optionTile(q.id, key,
                      q.options![key] as String? ?? '')),
              ],
            ),
          ),
        ),
        SafeArea(
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: FilledButton(
              onPressed: _loading ? null : _next,
              child: _loading
                  ? const SizedBox(
                      width: 22,
                      height: 22,
                      child: CircularProgressIndicator(
                        strokeWidth: 2.5,
                        color: NaraColors.white,
                      ),
                    )
                  : Text(_currentIndex == _questions.length - 1
                      ? 'Kumpulkan Jawaban'
                      : 'Lanjut'),
            ),
          ),
        ),
      ],
    );
  }

  Widget _optionTile(int qid, String key, String text) {
    final selected = _answers[qid] == key;
    return Padding(
      padding: const EdgeInsets.only(bottom: 10),
      child: InkWell(
        onTap: () => setState(() => _answers[qid] = key),
        borderRadius: BorderRadius.circular(12),
        child: Container(
          padding: const EdgeInsets.all(14),
          decoration: BoxDecoration(
            color: selected ? NaraColors.blue : NaraColors.white,
            borderRadius: BorderRadius.circular(12),
            border: Border.all(
              color: selected ? NaraColors.blue : NaraColors.black,
              width: 1.5,
            ),
          ),
          child: Row(
            children: [
              Container(
                width: 30,
                height: 30,
                decoration: BoxDecoration(
                  color: selected ? NaraColors.white : Colors.transparent,
                  shape: BoxShape.circle,
                  border: Border.all(
                    color: selected ? NaraColors.white : NaraColors.muted,
                  ),
                ),
                child: Center(
                  child: Text(
                    key,
                    style: TextStyle(
                      fontWeight: FontWeight.w800,
                      color: selected ? NaraColors.blue : NaraColors.muted,
                    ),
                  ),
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: Text(
                  text,
                  style: TextStyle(
                    color: selected ? NaraColors.white : NaraColors.black,
                    fontWeight: FontWeight.w500,
                  ),
                ),
              ),
              if (selected)
                const Icon(Icons.check_circle,
                    color: NaraColors.white, size: 20),
            ],
          ),
        ),
      ),
    );
  }

  Widget _resultView(PracticeSession result) {
    final correct = result.correctCount;
    final total = result.totalQuestions;
    final wrong = result.answers.where((a) => !a.isCorrect).toList();
    return ListView(
      padding: const EdgeInsets.all(20),
      children: [
        Container(
          padding: const EdgeInsets.all(24),
          decoration: BoxDecoration(
            color: NaraColors.blue,
            borderRadius: BorderRadius.circular(14),
          ),
          child: Column(
            children: [
              const Text(
                'HASIL LATIHAN',
                style: TextStyle(
                  color: NaraColors.white,
                  fontWeight: FontWeight.w800,
                  letterSpacing: 1.2,
                ),
              ),
              const SizedBox(height: 12),
              Text(
                '${result.percentage.toStringAsFixed(1)}%',
                style: const TextStyle(
                  color: NaraColors.white,
                  fontSize: 44,
                  fontWeight: FontWeight.w900,
                ),
              ),
              const SizedBox(height: 6),
              Text(
                'Benar $correct dari $total soal',
                style: const TextStyle(color: NaraColors.white, fontSize: 14),
              ),
              const SizedBox(height: 6),
              Text(
                'Skor ${result.totalScore}/${result.maxScore}',
                style: const TextStyle(
                  color: NaraColors.white,
                  fontSize: 14,
                  fontWeight: FontWeight.w600,
                ),
              ),
            ],
          ),
        ),
        const SizedBox(height: 20),
        if (wrong.isEmpty)
          const Card(
            child: Padding(
              padding: EdgeInsets.all(20),
              child: Row(
                children: [
                  Icon(Icons.celebration, color: NaraColors.green),
                  SizedBox(width: 12),
                  Expanded(
                    child: Text(
                      'Semua jawaban benar! Hebat!',
                      style: TextStyle(
                        fontWeight: FontWeight.w700,
                        color: NaraColors.black,
                      ),
                    ),
                  ),
                ],
              ),
            ),
          )
        else ...[
          const Text(
            'Pembahasan Jawaban yang Salah',
            style: TextStyle(
              fontSize: 16,
              fontWeight: FontWeight.w800,
              color: NaraColors.black,
            ),
          ),
          const SizedBox(height: 12),
          ...wrong.map((a) => _wrongCard(a)),
        ],
        const SizedBox(height: 16),
        FilledButton(
          onPressed: () => setState(() {
            _started = false;
            _result = null;
          }),
          style: FilledButton.styleFrom(
            backgroundColor: NaraColors.pink,
          ),
          child: const Text('Latihan Lagi'),
        ),
      ],
    );
  }

  Widget _wrongCard(AnswerExplanation a) {
    final q = _questions.where((q) => q.id == a.questionId).firstOrNull;
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text(
              q?.questionText ?? '',
              style: const TextStyle(
                fontWeight: FontWeight.w700,
                color: NaraColors.black,
              ),
            ),
            const SizedBox(height: 10),
            Row(
              children: [
                const Icon(Icons.close, color: NaraColors.red, size: 18),
                const SizedBox(width: 6),
                Text(
                  'Jawabanmu: ${a.userAnswer}',
                  style: const TextStyle(
                    color: NaraColors.red,
                    decoration: TextDecoration.lineThrough,
                  ),
                ),
              ],
            ),
            const SizedBox(height: 4),
            Row(
              children: [
                const Icon(Icons.check, color: NaraColors.green, size: 18),
                const SizedBox(width: 6),
                Text(
                  'Benar: ${a.correctAnswer}',
                  style: const TextStyle(
                    color: NaraColors.green,
                    fontWeight: FontWeight.w600,
                  ),
                ),
              ],
            ),
            if (a.explanation != null && a.explanation!.isNotEmpty) ...[
              const SizedBox(height: 10),
              Text(
                a.explanation!,
                style: const TextStyle(
                  color: NaraColors.muted,
                  fontSize: 13,
                  height: 1.5,
                ),
              ),
            ],
          ],
        ),
      ),
    );
  }
}