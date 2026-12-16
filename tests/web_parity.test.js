const data = require('../web/data.js');
const k09 = require('../web/app.js');

function scored(id) {
  const rows = k09.computeScores(data.map(function (c) { return Object.assign({}, c); }));
  return k09.linearSearchById(rows, id);
}

function fixture(id, judul, kategori) {
  return k09.classify({
    id: id,
    judul: judul,
    kategori: kategori,
    tahunTerbit: 2020,
    eksemplar: 2,
    kondisiFisik: 2,
    frekuensiPinjam: 5,
    trenPermintaan: 1.0,
    tingkatKebutuhan: 2,
    dataOrigin: 'SYNTHETIC',
    seed: 42
  });
}

function vector(name, c) {
  const scoredOne = Object.prototype.hasOwnProperty.call(c, 'skorKategori') ? c : k09.computeScores([c])[0];
  const alasan = scoredOne.alasanStatus || '-';
  console.log('vector;' + name + ';' + scoredOne.id + ';' + scoredOne.status +
    ';m1=' + k09.format2(scoredOne.m1) +
    ';m2=' + k09.format2(scoredOne.m2) +
    ';s=' + k09.format2(scoredOne.s) +
    ';alasan=' + alasan);
}

vector('V1', scored('K09-002'));
vector('V2', scored('K09-001'));
vector('V3', scored('K09-018'));
vector('V4', fixture('X1', 'Judul Invalid', 'Komik'));
vector('V5', fixture('I1', '', 'Fiksi'));

const ranking = k09.buildRanking(data);
console.log('ranking;' + ranking.slice(0, 5).map(function (c) { return c.id; }).join(','));

const byId = k09.linearSearchById(data, 'K09-015');
const idsId = byId ? [byId.id] : [];
console.log('search;id;K09-015;count=' + idsId.length + ';ids=' + idsId.join(','));

const byKat = k09.linearSearchByKategori(data, 'Referensi');
console.log('search;kategori;Referensi;count=' + byKat.length +
  ';ids=' + byKat.map(function (c) { return c.id; }).join(','));

const byJudul = k09.linearSearchByJudul(data, 'Ensiklopedia');
console.log('search;judul;Ensiklopedia;count=' + byJudul.length +
  ';ids=' + byJudul.map(function (c) { return c.id; }).join(','));
