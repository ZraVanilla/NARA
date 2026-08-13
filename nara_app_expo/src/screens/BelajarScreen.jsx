import React, { useCallback, useEffect, useState } from 'react';
import {
  FlatList,
  Modal,
  Pressable,
  ScrollView,
  StyleSheet,
  Text,
  TextInput,
  View,
  ActivityIndicator,
} from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';
import { colors, border, shadow, shadowSm } from '../theme';
import { Card, Badge, Pill } from '../components/Card';
import { useAuth } from '../context/AuthContext';
import * as api from '../api';

const SUBJECTS = ['Semua', 'Algoritma', 'Pemrograman', 'Web', 'Kecerdasan Artifisial'];

function parseBlocks(content) {
  const blocks = [];
  const lines = String(content || '')
    .split(/\n+/)
    .map((l) => l.trim())
    .filter(Boolean);
  for (const line of lines) {
    const yt = line.match(
      /(?:youtube\.com\/(?:watch\?v=|embed\/|shorts\/)|youtu\.be\/)([\w-]{6,})/,
    );
    if (yt) {
      blocks.push({
        type: 'video',
        url: `https://www.youtube.com/embed/${yt[1]}`,
      });
      continue;
    }
    if (/^https?:\/\/\S+\.(png|jpe?g|gif|webp|svg)(\?\S*)?$/i.test(line)) {
      blocks.push({ type: 'image', url: line });
      continue;
    }
    if (/^#{1,4}\s/.test(line)) {
      blocks.push({ type: 'heading', text: line.replace(/^#{1,4}\s/, '') });
      continue;
    }
    if (line.startsWith('- ')) {
      blocks.push({ type: 'list', text: line.slice(2) });
      continue;
    }
    blocks.push({ type: 'para', text: line });
  }
  return blocks;
}

export default function BelajarScreen({ navigation }) {
  const { user } = useAuth();
  const [materials, setMaterials] = useState([]);
  const [filtered, setFiltered] = useState([]);
  const [search, setSearch] = useState('');
  const [levelFilter, setLevelFilter] = useState('all');
  const [subjectFilter, setSubjectFilter] = useState('Semua');
  const [loading, setLoading] = useState(true);
  const [open, setOpen] = useState(null); // { material }
  const [materialPages, setMaterialPages] = useState([]);
  const [pageIdx, setPageIdx] = useState(0);
  const [doneSaving, setDoneSaving] = useState(false);

  const userLevel = (user?.education_level || '').trim().toUpperCase();
  const jenjang = userLevel ? userLevel.split('-')[0] : '';

  useEffect(() => {
    setLoading(true);
    api
      .getMaterials()
      .then(setMaterials)
      .catch(() => setMaterials([]))
      .finally(() => setLoading(false));
  }, []);

  useEffect(() => {
    const q = search.toLowerCase();
    let items = materials.filter((m) => {
      const lev = (m.education_level || '').toUpperCase();
      const matchLevel =
        levelFilter === 'all' ||
        (levelFilter.includes('-')
          ? lev === levelFilter
          : lev.startsWith(levelFilter));
      const hay =
        `${m.subject || ''} ${m.description || ''} ${m.title || ''} ${m.keywords || ''}`.toLowerCase();
      const matchSubject =
        subjectFilter === 'Semua' || hay.includes(subjectFilter.toLowerCase());
      const matchSearch =
        !q ||
        m.title?.toLowerCase().includes(q) ||
        (m.description || m.summary || '')?.toLowerCase().includes(q);
      return matchLevel && matchSubject && matchSearch;
    });
    setFiltered(items);
  }, [materials, search, levelFilter, subjectFilter]);

  const jenjangOrder = ['SD', 'SMP', 'SMA', 'SMK'];
  const grouped = {};
  filtered.forEach((m) => {
    const key = (m.education_level || 'SD').split('-')[0].toUpperCase();
    (grouped[key] = grouped[key] || []).push(m);
  });

  const openMaterial = async (m) => {
    setOpen(m);
    setPageIdx(0);
    setDoneSaving(false);
    try {
      api.startProgress(m.id).catch(() => {});
      const detail = await api.getMaterial(m.id);
      const content = detail.content || detail.summary || 'Konten belum tersedia.';
      const blocks = parseBlocks(content);
      const pages = [];
      for (let i = 0; i < blocks.length; i += 3) {
        pages.push(blocks.slice(i, i + 3));
      }
      setMaterialPages(pages.length ? pages : [[{ type: 'para', text: content }]]);
    } catch (e) {
      setMaterialPages([
        [{ type: 'para', text: 'Gagal memuat materi: ' + e.message }],
      ]);
    }
  };

  const renderBlock = (b) => {
    if (b.type === 'video') {
      return (
        <View style={styles.videoBox}>
          <Text style={styles.videoText}>▶ Video (buka di browser)</Text>
        </View>
      );
    }
    if (b.type === 'image') {
      return (
        <View style={styles.imageBox}>
          <Text style={styles.videoText}>🖼 Gambar materi</Text>
        </View>
      );
    }
    if (b.type === 'heading') {
      return <Text style={styles.blockHeading}>{b.text}</Text>;
    }
    if (b.type === 'list') {
      return (
        <Text style={styles.blockList}>
          {'\u2022'} {b.text}
        </Text>
      );
    }
    return <Text style={styles.blockPara}>{b.text}</Text>;
  };

  const renderItem = ({ item }) => (
    <Pressable onPress={() => openMaterial(item)}>
      <Card style={styles.materialCard}>
        <View style={styles.badgeRow}>
          <Badge text={item.difficulty || 'pemula'} color={colors.blue} />
          <Badge text={item.education_level || 'SD'} color={colors.white} />
        </View>
        <Text style={styles.materialTitle}>{item.title}</Text>
        <Text style={styles.materialDesc}>
          {item.description || item.summary || 'Tidak ada deskripsi'}
        </Text>
      </Card>
    </Pressable>
  );

  return (
    <SafeAreaView style={styles.safe} edges={['top']}>
      <View style={styles.header}>
        <Text style={styles.title}>Belajar</Text>
        <Text style={styles.sub}>Jelajahi materi KKA sesuai jenjangmu</Text>
      </View>

      <TextInput
        style={styles.search}
        placeholder="Cari materi..."
        value={search}
        onChangeText={setSearch}
      />

      <View style={styles.pillRow}>
        <Pill
          text={jenjang || 'Semua'}
          active={levelFilter !== 'all'}
          onPress={() => setLevelFilter((p) => (p === 'all' ? jenjang : 'all'))}
        />
      </View>

      <View style={styles.pillRow}>
        {SUBJECTS.map((s) => (
          <Pill
            key={s}
            text={s}
            active={subjectFilter === s}
            onPress={() => setSubjectFilter(s)}
          />
        ))}
      </View>

      {loading ? (
        <ActivityIndicator color={colors.blue} style={{ marginTop: 60 }} />
      ) : (
        <ScrollView contentContainerStyle={styles.list}>
          {jenjangOrder
            .filter((k) => grouped[k])
            .map((k) => (
              <View key={k} style={styles.group}>
                <View style={styles.groupHeader}>
                  <Text style={styles.groupHeaderText}>{k}</Text>
                </View>
                {grouped[k].map((m) => (
                  <View key={m.id}>{renderItem({ item: m })}</View>
                ))}
              </View>
            ))}
          {filtered.length === 0 && (
            <Text style={styles.empty}>Belum ada materi tersedia.</Text>
          )}
        </ScrollView>
      )}

      {/* Material Modal */}
      <Modal visible={!!open} animationType="slide" onRequestClose={() => setOpen(null)}>
        <SafeAreaView style={styles.safe}>
          <View style={styles.modalHeader}>
            <Text style={styles.modalTitle} numberOfLines={2}>
              {open?.title || 'Materi'}
            </Text>
            <Pressable onPress={() => setOpen(null)} style={styles.closeBtn}>
              <Text style={styles.closeText}>✕</Text>
            </Pressable>
          </View>
          {open && (
            <View style={styles.modalMeta}>
              <Badge text={open.education_level} color={colors.black} />
              <Badge text={open.subject} color={colors.white} />
              <Badge text={open.difficulty || 'pemula'} color={colors.blue} />
            </View>
          )}
          <ScrollView
            style={styles.modalBody}
            contentContainerStyle={styles.modalBodyContent}
          >
            {(materialPages[pageIdx] || []).map((b, i) => (
              <View key={i}>{renderBlock(b)}</View>
            ))}
          </ScrollView>
          <View style={styles.modalFooter}>
            <Pressable
              disabled={pageIdx <= 0}
              onPress={() => setPageIdx((p) => Math.max(0, p - 1))}
              style={[styles.pageBtn, pageIdx <= 0 && styles.pageBtnDisabled]}
            >
              <Text style={styles.pageBtnText}>&larr; Sebelumnya</Text>
            </Pressable>
            <Text style={styles.pageInd}>
              {pageIdx + 1}/{materialPages.length}
            </Text>
            <Pressable
              disabled={pageIdx >= materialPages.length - 1}
              onPress={() =>
                setPageIdx((p) => Math.min(materialPages.length - 1, p + 1))
              }
              style={[
                styles.pageBtn,
                pageIdx >= materialPages.length - 1 && styles.pageBtnDisabled,
              ]}
            >
              <Text style={styles.pageBtnText}>Selanjutnya &rarr;</Text>
            </Pressable>
          </View>
          <Pressable
            style={styles.doneBtn}
            onPress={async () => {
              setDoneSaving(true);
              try {
                await api.updateProgress(open.id, { completed: true });
                setDoneSaving(false);
              } catch {
                setDoneSaving(false);
              }
            }}
          >
            <Text style={styles.doneBtnText}>
              {doneSaving ? 'Selesai ✓' : 'Tandai Selesai'}
            </Text>
          </Pressable>
        </SafeAreaView>
      </Modal>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: colors.white },
  header: { padding: 20, paddingBottom: 12 },
  title: { fontSize: 26, fontWeight: '800', color: colors.black },
  sub: { color: colors.muted, fontWeight: '500', marginTop: 4 },
  search: {
    marginHorizontal: 20,
    marginBottom: 12,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    paddingVertical: 14,
    paddingHorizontal: 16,
    fontSize: 15,
    color: colors.black,
  },
  pillRow: {
    flexDirection: 'row',
    gap: 10,
    paddingHorizontal: 20,
    marginBottom: 10,
    flexWrap: 'wrap',
  },
  list: { padding: 20, paddingTop: 4, paddingBottom: 40 },
  group: { marginBottom: 28 },
  groupHeader: {
    alignSelf: 'flex-start',
    backgroundColor: colors.black,
    paddingHorizontal: 20,
    paddingVertical: 8,
    borderRadius: 8,
    marginBottom: 14,
    ...shadowSm,
  },
  groupHeaderText: { color: colors.white, fontWeight: '800', letterSpacing: 1 },
  materialCard: { marginBottom: 14, ...shadow },
  badgeRow: { flexDirection: 'row', gap: 8, marginBottom: 10 },
  materialTitle: { fontSize: 18, fontWeight: '700', color: colors.black, marginBottom: 6 },
  materialDesc: { fontSize: 14, opacity: 0.7, color: colors.black },
  empty: { textAlign: 'center', padding: 40, color: colors.mutedLight },
  modalHeader: {
    flexDirection: 'row',
    alignItems: 'flex-start',
    justifyContent: 'space-between',
    padding: 20,
    paddingBottom: 8,
  },
  modalTitle: {
    flex: 1,
    fontSize: 20,
    fontWeight: '800',
    color: colors.black,
    marginRight: 12,
  },
  closeBtn: { padding: 4 },
  closeText: { fontSize: 26, color: colors.black, fontWeight: '700' },
  modalMeta: { flexDirection: 'row', flexWrap: 'wrap', gap: 8, paddingHorizontal: 20 },
  modalBody: { flex: 1 },
  modalBodyContent: { padding: 20, paddingBottom: 40 },
  blockPara: { fontSize: 15, lineHeight: 24, marginBottom: 16, color: colors.black },
  blockHeading: { fontSize: 16, fontWeight: '700', marginVertical: 8, color: colors.black },
  blockList: { marginBottom: 8, paddingLeft: 20, color: colors.black, fontSize: 15 },
  videoBox: {
    height: 180,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    alignItems: 'center',
    justifyContent: 'center',
    marginBottom: 16,
    backgroundColor: colors.black,
  },
  imageBox: {
    height: 140,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    alignItems: 'center',
    justifyContent: 'center',
    marginBottom: 16,
  },
  videoText: { color: colors.white, fontWeight: '700' },
  modalFooter: {
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'space-between',
    padding: 16,
    paddingBottom: 8,
    borderTopWidth: 1,
    borderTopColor: 'rgba(17,17,17,0.1)',
  },
  pageBtn: {
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 8,
    paddingHorizontal: 14,
    paddingVertical: 10,
    backgroundColor: colors.white,
  },
  pageBtnDisabled: { opacity: 0.4 },
  pageBtnText: { fontWeight: '700', fontSize: 13, color: colors.black },
  pageInd: { fontWeight: '700', fontSize: 14, color: colors.black },
  doneBtn: {
    margin: 16,
    marginTop: 8,
    backgroundColor: colors.pink,
    borderWidth: border.width,
    borderColor: colors.black,
    borderRadius: 12,
    paddingVertical: 14,
    alignItems: 'center',
    ...shadowSm,
  },
  doneBtnText: { color: colors.white, fontWeight: '800', fontSize: 15 },
});