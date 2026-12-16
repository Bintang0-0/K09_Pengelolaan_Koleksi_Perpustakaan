(function (root) {
  const KATEGORI = ['Buku teks', 'Referensi', 'Fiksi', 'Majalah', 'Lainnya'];
  const RUBRIK = {
    'Buku teks': 80,
    'Referensi': 100,
    'Fiksi': 40,
    'Majalah': 30,
    'Lainnya': 20
  };
  const EMPTY = ['', 'N/A', 'NA', '-', 'null'];

  function benefit(x, min, max) {
    if (max === min) return 50;
    return 100 * (x - min) / (max - min);
  }

  function cost(x, min, max) {
    if (max === min) return 50;
    return 100 * (max - x) / (max - min);
  }

  function level(n) {
    return 25 * n;
  }

  function kategoriScore(kategori) {
    return Object.prototype.hasOwnProperty.call(RUBRIK, kategori) ? RUBRIK[kategori] : 0;
  }

  function isEmpty(value) {
    return EMPTY.indexOf(String(value).trim()) !== -1;
  }

  function classify(raw) {
    const c = Object.assign({}, raw);
    if (isEmpty(c.id) || isEmpty(c.judul) || isEmpty(c.kategori) ||
        isEmpty(c.tahunTerbit) || isEmpty(c.eksemplar) || isEmpty(c.kondisiFisik) ||
        isEmpty(c.frekuensiPinjam) || isEmpty(c.trenPermintaan) || isEmpty(c.tingkatKebutuhan)) {
      c.status = 'DATA_INCOMPLETE';
      c.alasanStatus = 'field wajib kosong/N/A';
      return c;
    }
    if (KATEGORI.indexOf(c.kategori) === -1) {
      c.status = 'INVALID';
      c.alasanStatus = 'kategori tidak dikenal';
      return c;
    }
    if (c.tahunTerbit < 1990 || c.tahunTerbit > 2026) {
      c.status = 'INVALID';
      c.alasanStatus = 'tahun_terbit di luar rentang';
      return c;
    }
    if (c.eksemplar < 1 || c.eksemplar > 12) {
      c.status = 'INVALID';
      c.alasanStatus = 'eksemplar di luar 1-12';
      return c;
    }
    if (c.kondisiFisik < 0 || c.kondisiFisik > 4) {
      c.status = 'INVALID';
      c.alasanStatus = 'kondisi_fisik di luar 0-4';
      return c;
    }
    if (c.frekuensiPinjam < 0 || c.frekuensiPinjam > 90) {
      c.status = 'INVALID';
      c.alasanStatus = 'frekuensi_pinjam di luar 0-90';
      return c;
    }
    if (c.trenPermintaan < -35 || c.trenPermintaan > 45) {
      c.status = 'INVALID';
      c.alasanStatus = 'tren_permintaan di luar -35..45';
      return c;
    }
    if (c.tingkatKebutuhan < 0 || c.tingkatKebutuhan > 4) {
      c.status = 'INVALID';
      c.alasanStatus = 'tingkat_kebutuhan di luar 0-4';
      return c;
    }
    c.status = 'VALID';
    c.alasanStatus = '';
    return c;
  }

  function buildContext(records) {
    const ctx = {
      minTahun: 0, maxTahun: 0,
      minEksemplar: 0, maxEksemplar: 0,
      minFrekuensi: 0, maxFrekuensi: 0,
      minTren: 0, maxTren: 0,
      validCount: 0
    };
    let first = true;
    for (let i = 0; i < records.length; i++) {
      const c = records[i];
      if (c.status !== 'VALID') continue;
      if (first) {
        ctx.minTahun = ctx.maxTahun = c.tahunTerbit;
        ctx.minEksemplar = ctx.maxEksemplar = c.eksemplar;
        ctx.minFrekuensi = ctx.maxFrekuensi = c.frekuensiPinjam;
        ctx.minTren = ctx.maxTren = c.trenPermintaan;
        first = false;
      } else {
        if (c.tahunTerbit < ctx.minTahun) ctx.minTahun = c.tahunTerbit;
        if (c.tahunTerbit > ctx.maxTahun) ctx.maxTahun = c.tahunTerbit;
        if (c.eksemplar < ctx.minEksemplar) ctx.minEksemplar = c.eksemplar;
        if (c.eksemplar > ctx.maxEksemplar) ctx.maxEksemplar = c.eksemplar;
        if (c.frekuensiPinjam < ctx.minFrekuensi) ctx.minFrekuensi = c.frekuensiPinjam;
        if (c.frekuensiPinjam > ctx.maxFrekuensi) ctx.maxFrekuensi = c.frekuensiPinjam;
        if (c.trenPermintaan < ctx.minTren) ctx.minTren = c.trenPermintaan;
        if (c.trenPermintaan > ctx.maxTren) ctx.maxTren = c.trenPermintaan;
      }
      ctx.validCount++;
    }
    return ctx;
  }

  function computeScores(records) {
    const ctx = buildContext(records);
    const out = [];
    for (let i = 0; i < records.length; i++) {
      const c = Object.assign({}, records[i]);
      c.skorKategori = 0;
      c.skorKebaruan = 0;
      c.skorKelangkaan = 0;
      c.skorKondisi = 0;
      c.skorFrekuensi = 0;
      c.skorTren = 0;
      c.skorKebutuhan = 0;
      c.m1 = 0;
      c.m2 = 0;
      c.s = 0;
      if (c.status === 'VALID') {
        c.skorKategori = kategoriScore(c.kategori);
        c.skorKebaruan = benefit(c.tahunTerbit, ctx.minTahun, ctx.maxTahun);
        c.skorKelangkaan = cost(c.eksemplar, ctx.minEksemplar, ctx.maxEksemplar);
        c.skorKondisi = level(c.kondisiFisik);
        c.skorFrekuensi = benefit(c.frekuensiPinjam, ctx.minFrekuensi, ctx.maxFrekuensi);
        c.skorTren = benefit(c.trenPermintaan, ctx.minTren, ctx.maxTren);
        c.skorKebutuhan = level(c.tingkatKebutuhan);
        c.m1 = 0.50 * c.skorKategori + 0.20 * c.skorKebaruan +
               0.15 * c.skorKelangkaan + 0.15 * c.skorKondisi;
        c.m2 = 0.50 * c.skorFrekuensi + 0.30 * c.skorTren + 0.20 * c.skorKebutuhan;
        c.s = 0.50 * c.m1 + 0.50 * c.m2;
      }
      out.push(c);
    }
    return out;
  }

  function better(a, b) {
    if (a.s !== b.s) return a.s > b.s;
    if (a.m1 !== b.m1) return a.m1 > b.m1;
    return a.id < b.id;
  }

  function selectionSortRanking(rows) {
    const data = rows.slice();
    for (let i = 0; i + 1 < data.length; i++) {
      let best = i;
      for (let j = i + 1; j < data.length; j++) {
        if (better(data[j], data[best])) best = j;
      }
      if (best !== i) {
        const tmp = data[i];
        data[i] = data[best];
        data[best] = tmp;
      }
    }
    return data;
  }

  function buildRanking(records) {
    const scored = computeScores(records);
    const valid = [];
    for (let i = 0; i < scored.length; i++) if (scored[i].status === 'VALID') valid.push(scored[i]);
    return selectionSortRanking(valid);
  }

  function linearSearchById(records, id) {
    for (let i = 0; i < records.length; i++) if (records[i].id === id) return records[i];
    return null;
  }

  function linearSearchByKategori(records, kategori) {
    const found = [];
    for (let i = 0; i < records.length; i++) if (records[i].kategori === kategori) found.push(records[i]);
    return found;
  }

  function containsIgnoreCase(text, keyword) {
    const a = String(text).toLowerCase();
    const b = String(keyword).toLowerCase();
    if (b === '') return true;
    if (b.length > a.length) return false;
    for (let i = 0; i + b.length <= a.length; i++) {
      let same = true;
      for (let j = 0; j < b.length; j++) {
        if (a[i + j] !== b[j]) { same = false; break; }
      }
      if (same) return true;
    }
    return false;
  }

  function linearSearchByJudul(records, keyword) {
    const found = [];
    for (let i = 0; i < records.length; i++) if (containsIgnoreCase(records[i].judul, keyword)) found.push(records[i]);
    return found;
  }

  function format2(v) {
    return Number(v).toFixed(2);
  }

  const api = {
    benefit: benefit,
    cost: cost,
    level: level,
    kategoriScore: kategoriScore,
    classify: classify,
    buildContext: buildContext,
    computeScores: computeScores,
    better: better,
    selectionSortRanking: selectionSortRanking,
    buildRanking: buildRanking,
    linearSearchById: linearSearchById,
    linearSearchByKategori: linearSearchByKategori,
    linearSearchByJudul: linearSearchByJudul,
    containsIgnoreCase: containsIgnoreCase,
    format2: format2
  };

  root.K09 = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;

  if (typeof document === 'undefined') return;

  const source = (typeof K09_DATA !== 'undefined') ? K09_DATA : [];
  let records = computeScores(source.map(function (c) { return Object.assign({}, c); }));

  function el(id) { return document.getElementById(id); }

  function statusBadge(status) {
    const cls = status === 'VALID' ? 'ok' : (status === 'DATA_INCOMPLETE' ? 'warn' : 'bad');
    return '<span class="badge ' + cls + '">' + status + '</span>';
  }

  function renderTable(rows) {
    const body = el('dataBody');
    if (!body) return;
    let html = '';
    for (let i = 0; i < rows.length; i++) {
      const c = rows[i];
      const reason = c.alasanStatus ? ' <small>(' + c.alasanStatus + ')</small>' : '';
      html += '<tr><td>' + c.id + '</td><td>' + c.judul + '</td><td>' + c.kategori + '</td><td>' +
              c.tahunTerbit + '</td><td>' + c.eksemplar + '</td><td>' + format2(c.m1) +
              '</td><td>' + format2(c.m2) + '</td><td>' + format2(c.s) + '</td><td>' +
              statusBadge(c.status) + reason + '</td></tr>';
    }
    body.innerHTML = html;
    el('rowCount').textContent = String(rows.length);
    let valid = 0;
    for (let i = 0; i < rows.length; i++) if (rows[i].status === 'VALID') valid++;
    el('validCount').textContent = String(valid);
  }

  function renderRanking() {
    const rank = buildRanking(records);
    const body = el('rankBody');
    if (!body) return;
    let html = '';
    for (let i = 0; i < rank.length; i++) {
      const c = rank[i];
      html += '<tr><td>' + (i + 1) + '</td><td>' + c.id + '</td><td>' + c.judul +
              '</td><td>' + format2(c.m1) + '</td><td>' + format2(c.m2) + '</td><td>' +
              format2(c.s) + '</td></tr>';
    }
    body.innerHTML = html;
    el('rankCount').textContent = String(rank.length);
    const first = rank.length ? rank[0] : null;
    el('topRecord').textContent = first ? (first.id + ' - S=' + format2(first.s)) : '(tidak ada record VALID)';
  }

  function renderSearch() {
    const mode = el('searchMode').value;
    const key = el('searchKey').value;
    let found = [];
    if (mode === 'id') {
      const hit = linearSearchById(records, key);
      if (hit) found.push(hit);
    } else if (mode === 'kategori') {
      found = linearSearchByKategori(records, key);
    } else {
      found = linearSearchByJudul(records, key);
    }
    const box = el('searchResult');
    if (!box) return;
    if (!found.length) {
      box.innerHTML = '<p>Tidak ditemukan (Linear Search manual).</p>';
      return;
    }
    let html = '<p>Ditemukan ' + found.length + ' record.</p><ul>';
    for (let i = 0; i < found.length; i++) {
      html += '<li>' + found[i].id + ' - ' + found[i].judul + ' - ' + statusBadge(found[i].status) + '</li>';
    }
    box.innerHTML = html + '</ul>';
  }

  function handleAdd(event) {
    event.preventDefault();
    const raw = {
      id: el('newId').value.trim(),
      judul: el('newJudul').value.trim(),
      kategori: el('newKategori').value,
      tahunTerbit: parseInt(el('newTahun').value, 10),
      eksemplar: parseInt(el('newEksemplar').value, 10),
      kondisiFisik: parseInt(el('newKondisi').value, 10),
      frekuensiPinjam: parseInt(el('newFreq').value, 10),
      trenPermintaan: parseFloat(el('newTren').value),
      tingkatKebutuhan: parseInt(el('newButuh').value, 10),
      dataOrigin: 'SYNTHETIC',
      seed: 42
    };
    const checked = classify(raw);
    if (linearSearchById(records, checked.id)) {
      el('addResult').textContent = 'Gagal: ID duplikat.';
      return;
    }
    records.push(checked);
    records = computeScores(records);
    renderTable(records);
    renderRanking();
    el('addResult').textContent = 'ID ' + checked.id + ' tersimpan dengan status ' + checked.status +
      (checked.alasanStatus ? ' (' + checked.alasanStatus + ')' : '') + '.';
  }

  function bind() {
    el('btnRanking').addEventListener('click', renderRanking);
    el('btnSearch').addEventListener('click', renderSearch);
    el('formAdd').addEventListener('submit', handleAdd);
    el('btnReset').addEventListener('click', function () {
      records = computeScores(source.map(function (c) { return Object.assign({}, c); }));
      el('addResult').textContent = '';
      renderTable(records);
      renderRanking();
    });
  }

  renderTable(records);
  renderRanking();
  bind();
})(typeof globalThis !== 'undefined' ? globalThis : this);
