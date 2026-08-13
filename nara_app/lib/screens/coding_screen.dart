import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../api/nara_api.dart';
import '../models/coding.dart';
import '../theme.dart';

class CodingScreen extends StatefulWidget {
  const CodingScreen({super.key});

  @override
  State<CodingScreen> createState() => _CodingScreenState();
}

class _CodingScreenState extends State<CodingScreen> {
  final NaraApi _api = NaraApi();
  List<CodingExercise> _exercises = [];
  CodingExerciseDetail? _detail;
  int? _selectedId;
  final TextEditingController _code = TextEditingController();
  bool _loading = true;
  bool _submitting = false;
  CodingSubmission? _submission;

  @override
  void initState() {
    super.initState();
    _load();
  }

  @override
  void dispose() {
    _code.dispose();
    super.dispose();
  }

  Future<void> _load() async {
    setState(() {
      _loading = true;
    });
    try {
      final items = await _api.getCodingExercises();
      if (!mounted) return;
      setState(() {
        _exercises = items;
        _loading = false;
        if (_selectedId == null && items.isNotEmpty) {
          _selectedId = items.first.id;
        }
      });
      if (_selectedId != null) await _loadDetail(_selectedId!);
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() {
        _loading = false;
      });
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    }
  }

  Future<void> _loadDetail(int id) async {
    try {
      final detail = await _api.getCodingExercise(id);
      if (!mounted) return;
      setState(() {
        _detail = detail;
        _submission = null;
        if (_code.text.isEmpty) {
          _code.text = detail.starterCode;
        }
      });
    } on ApiException catch (e) {
      if (!mounted) return;
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    }
  }

  Future<void> _submit() async {
    if (_selectedId == null) return;
    setState(() => _submitting = true);
    try {
      final result = await _api.submitCoding(_selectedId!, _code.text);
      if (!mounted) return;
      setState(() {
        _submission = result;
        _submitting = false;
      });
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() => _submitting = false);
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Coding Lab')),
      body: _loading
          ? const Center(child: CircularProgressIndicator())
          : Column(
              children: [
                Container(
                  height: 52,
                  color: NaraColors.blue,
                  child: ListView(
                    scrollDirection: Axis.horizontal,
                    padding: const EdgeInsets.symmetric(horizontal: 12),
                    children: _exercises.map((e) {
                      final selected = e.id == _selectedId;
                      return Padding(
                        padding: const EdgeInsets.only(right: 8),
                        child: ChoiceChip(
                          label: Text(e.title),
                          selected: selected,
                          onSelected: (_) {
                            setState(() {
                              _selectedId = e.id;
                              _code.clear();
                            });
                            _loadDetail(e.id);
                          },
                          selectedColor: NaraColors.pink,
                          backgroundColor: NaraColors.white,
                          labelStyle: TextStyle(
                            color: selected
                                ? NaraColors.white
                                : NaraColors.black,
                            fontWeight: FontWeight.w600,
                            fontSize: 12,
                          ),
                        ),
                      );
                    }).toList(),
                  ),
                ),
                Expanded(
                  child: _detail == null
                      ? const Center(child: Text('Pilih exercise'))
                      : ListView(
                          padding: const EdgeInsets.all(16),
                          children: [
                            Text(
                              _detail!.title,
                              style: const TextStyle(
                                fontSize: 18,
                                fontWeight: FontWeight.w800,
                                color: NaraColors.black,
                              ),
                            ),
                            const SizedBox(height: 6),
                            Text(
                              _detail!.description,
                              style: const TextStyle(
                                color: NaraColors.muted,
                                height: 1.5,
                              ),
                            ),
                            const SizedBox(height: 16),
                            const Text(
                              'Tulis kode kamu',
                              style: TextStyle(
                                fontWeight: FontWeight.w700,
                                color: NaraColors.black,
                              ),
                            ),
                            const SizedBox(height: 8),
                            Container(
                              decoration: BoxDecoration(
                                color: const Color(0xFF1E1E2E),
                                borderRadius: BorderRadius.circular(12),
                                border: Border.all(
                                  color: NaraColors.black,
                                  width: 1.2,
                                ),
                              ),
                              child: TextField(
                                controller: _code,
                                maxLines: 12,
                                style: const TextStyle(
                                  color: NaraColors.white,
                                  fontFamily: 'monospace',
                                  fontSize: 13,
                                ),
                                decoration: const InputDecoration(
                                  border: InputBorder.none,
                                  contentPadding: EdgeInsets.all(14),
                                  filled: true,
                                  fillColor: Color(0xFF1E1E2E),
                                ),
                              ),
                            ),
                            const SizedBox(height: 16),
                            FilledButton(
                              onPressed: _submitting ? null : _submit,
                              child: _submitting
                                  ? const SizedBox(
                                      width: 22,
                                      height: 22,
                                      child: CircularProgressIndicator(
                                        strokeWidth: 2.5,
                                        color: NaraColors.white,
                                      ),
                                    )
                                  : const Text('Jalankan & Uji'),
                            ),
                            if (_submission != null) ...[
                              const SizedBox(height: 16),
                              _submissionCard(_submission!),
                            ],
                          ],
                        ),
                ),
              ],
            ),
    );
  }

  Widget _submissionCard(CodingSubmission s) {
    final color = s.passed ? NaraColors.green : NaraColors.red;
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: color.withValues(alpha: .08),
        borderRadius: BorderRadius.circular(12),
        border: Border.all(color: color, width: 1.5),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Row(
            children: [
              Icon(
                s.passed ? Icons.check_circle : Icons.error,
                color: color,
              ),
              const SizedBox(width: 8),
              Text(
                s.passed ? 'Semua tes lulus!' : 'Tes gagal',
                style: TextStyle(
                  fontWeight: FontWeight.w800,
                  color: color,
                ),
              ),
              const Spacer(),
              Text(
                '${s.pointsEarned} poin',
                style: TextStyle(fontWeight: FontWeight.w700, color: color),
              ),
            ],
          ),
          const SizedBox(height: 8),
          Text(
            '${s.passedCount}/${s.totalCount} tes lulus • ${s.executionTimeMs}ms',
            style: const TextStyle(color: NaraColors.muted, fontSize: 13),
          ),
          if (s.output.isNotEmpty) ...[
            const SizedBox(height: 8),
            Text(
              s.output,
              style: const TextStyle(
                fontFamily: 'monospace',
                fontSize: 12,
                color: NaraColors.black,
              ),
            ),
          ],
          if (s.errorMessage.isNotEmpty) ...[
            const SizedBox(height: 8),
            Text(
              s.errorMessage,
              style: const TextStyle(
                fontFamily: 'monospace',
                fontSize: 12,
                color: NaraColors.red,
              ),
            ),
          ],
        ],
      ),
    );
  }
}