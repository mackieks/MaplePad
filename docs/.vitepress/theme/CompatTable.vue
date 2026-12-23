<!-- searchable, sortable, paged game list from content/compatibility.csv, styled like signal-table.css -->
<script setup lang="ts">
import { computed, ref, watch } from 'vue'
import csv from '../../content/compatibility.csv?raw'

// best to worst, with the original compatibility sheet's definitions
const ratings = [
  { name: 'Perfect', about: 'No known issues' },
  { name: 'Great', about: 'Controller and peripherals work as intended with only minor bugs' },
  { name: 'Playable', about: 'Controller works but with known peripheral bugs' },
  { name: 'Poor', about: 'Controller and peripheral issues' },
  { name: 'Untested', about: 'Not tested yet' },
]
const columns = ['Game', 'Rating', 'Tested', 'Notes']

// quoted fields may contain commas, line breaks and doubled quotes
function parseCsv(text: string) {
  const rows: string[][] = [[]]

  for (const [, quoted, plain, end] of text.replace(/^\uFEFF/, '').trimEnd().matchAll(/(?:"((?:[^"]|"")*)"|([^",\r\n]*))(,|\r?\n|$)/g)) {
    rows[rows.length - 1].push((quoted?.replaceAll('""', '"') ?? plain).trim())

    if (end === '') {
      break
    }

    if (end !== ',') {
      rows.push([])
    }
  }

  return rows
}

const games = parseCsv(csv).slice(1).filter((row) => row[0])
const counts = Object.fromEntries(ratings.map(({ name }) => [name, games.filter((row) => row[1] === name).length]))
const usedRatings = ratings.filter(({ name }) => counts[name])

const search = ref('')
const rating = ref('')
const sortColumn = ref(0)
const descending = ref(false)
const pageSize = ref(25)
const page = ref(1)

const matches = computed(() => {
  const words = search.value.toLowerCase().split(/\s+/).filter(Boolean)
  const found = games.filter((row) => (!rating.value || row[1] === rating.value) && words.every((word) => row.join(' ').toLowerCase().includes(word)))
  const rank = (row: string[]) => ratings.findIndex(({ name }) => name === row[1])
  const byName = (a: string[], b: string[]) => a[0].localeCompare(b[0], 'en', { numeric: true, sensitivity: 'base' })
  const direction = descending.value ? -1 : 1

  return found.sort((a, b) => {
    // untested games stay at the end when sorting by a result, in either direction
    if (sortColumn.value && (a[1] === 'Untested') !== (b[1] === 'Untested')) {
      return b[1] === 'Untested' ? -1 : 1
    }

    const order = sortColumn.value === 0 ? byName(a, b) : sortColumn.value === 1 ? rank(a) - rank(b) : a[2].localeCompare(b[2], 'en', { numeric: true })
    return order * direction || byName(a, b)
  })
})

const pageCount = computed(() => Math.max(1, Math.ceil(matches.value.length / pageSize.value)))
const first = computed(() => (page.value - 1) * pageSize.value)
const shown = computed(() => matches.value.slice(first.value, first.value + pageSize.value))

// the first and last page plus the current page's neighbors; 0 marks a gap
const pages = computed(() => {
  const list: number[] = []

  for (let n = 1; n <= pageCount.value; n++) {
    if (n === 1 || n === pageCount.value || Math.abs(n - page.value) <= 1) {
      list.push(n)
    } else if (list[list.length - 1] !== 0) {
      list.push(0)
    }
  }

  return list
})

const summary = computed(() => {
  const total = matches.value.length
  const range = total ? `${first.value + 1}–${first.value + shown.value.length} of ${total}` : 'No matching games'
  const about = ratings.find(({ name }) => name === rating.value)?.about
  return about ? `${range} · ${about}` : range
})

watch([search, rating, pageSize, sortColumn, descending], () => { page.value = 1 })

function sortBy(column: number) {
  descending.value = sortColumn.value === column && !descending.value
  sortColumn.value = column
}
</script>

<template>
  <div class="compat">
    <div class="compat-bar">
      <input v-model="search" type="search" placeholder="Search games or notes" aria-label="Search games or notes">
      <div v-if="usedRatings.length" class="compat-ratings" role="group" aria-label="Filter by rating">
        <button type="button" :aria-pressed="!rating" @click="rating = ''">All <span>{{ games.length }}</span></button>
        <button
          v-for="r in usedRatings" :key="r.name" type="button" :class="r.name.toLowerCase()" :title="r.about"
          :aria-pressed="rating === r.name" @click="rating = rating === r.name ? '' : r.name"
        >{{ r.name }} <span>{{ counts[r.name] }}</span></button>
      </div>
    </div>

    <table>
      <thead>
        <tr>
          <th
            v-for="(column, i) in columns" :key="column" scope="col"
            :aria-sort="i === 3 ? undefined : sortColumn !== i ? 'none' : descending ? 'descending' : 'ascending'"
          >
            <button v-if="i < 3" type="button" @click="sortBy(i)">{{ column }}<i aria-hidden="true">{{ sortColumn !== i ? '' : descending ? '▾' : '▴' }}</i></button>
            <template v-else>{{ column }}</template>
          </th>
        </tr>
      </thead>
      <tbody>
        <tr v-for="row in shown" :key="row[0]">
          <td>{{ row[0] }}</td>
          <td :class="row[1].toLowerCase()">{{ row[1] }}</td>
          <td>{{ row[2] }}</td>
          <td>{{ row[3] }}</td>
        </tr>
      </tbody>
    </table>

    <div class="compat-foot">
      <span aria-live="polite">{{ summary }}</span>
      <label>Rows <select v-model.number="pageSize"><option>25</option><option>50</option><option>100</option></select></label>
      <nav aria-label="Compatibility pages">
        <button type="button" aria-label="Previous page" :disabled="page === 1" @click="page--">‹</button>
        <template v-for="(n, i) in pages" :key="i">
          <span v-if="!n">…</span>
          <button v-else type="button" :aria-label="`Page ${n}`" :aria-current="n === page ? 'page' : undefined" @click="page = n">{{ n }}</button>
        </template>
        <button type="button" aria-label="Next page" :disabled="page === pageCount" @click="page++">›</button>
      </nav>
    </div>
  </div>
</template>

<style scoped>
.compat {
  margin: 16px 0 32px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-soft);
  font-size: 13px;
  line-height: 20px;
}

.compat-bar, .compat-foot {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 6px 16px;
  padding: 6px 10px;
}

.compat input {
  flex: 1 1 180px;
  min-width: 0;
  padding: 3px 8px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg);
}
.compat input:focus-visible { border-color: var(--vp-c-brand-1); outline: none; }

.compat button { color: var(--vp-c-text-2); }
.compat button:hover:not(:disabled) { color: var(--vp-c-text-1); }
.compat button:disabled { opacity: 0.35; cursor: default; }
.compat button:focus-visible, .compat select:focus-visible { outline: 1px solid var(--vp-c-brand-1); }

/* rating filters are plain text tabs; the underline marks the active one */
.compat-ratings { display: flex; flex-wrap: wrap; gap: 0 12px; }
.compat-ratings button { padding: 3px 0; border-bottom: 2px solid transparent; font-weight: 600; }
.compat-ratings span { font-weight: 400; color: var(--vp-c-text-3); }
.compat-ratings button[aria-pressed='true'] { color: var(--vp-c-text-1); border-bottom-color: var(--vp-c-brand-1); }

.compat table { display: table; width: 100%; margin: 0; border-collapse: collapse; font-size: 13px; line-height: 20px; }
.compat tr { border: 0; background: none; }
.compat tbody tr { border-top: 1px solid var(--vp-c-divider); }
.compat tbody tr:hover { background: var(--vp-c-default-soft); }
.compat th, .compat td { padding: 3px 10px; border: 0; text-align: left; vertical-align: top; font-size: 13px; }
.compat th { border-top: 1px solid var(--vp-c-divider); background: var(--vp-c-bg); color: var(--vp-c-text-2); font-weight: 600; white-space: nowrap; }
.compat th button { font-weight: 600; }
.compat th i { display: inline-block; width: 12px; padding-left: 3px; font-style: normal; color: var(--vp-c-brand-1); }
.compat td:first-child { min-width: 150px; color: var(--vp-c-text-1); }
.compat td:nth-child(3) { color: var(--vp-c-text-2); }
.compat td:last-child { width: 50%; color: var(--vp-c-text-2); }

/* a square swatch before the word, so the rating never relies on color alone */
.compat td:nth-child(2) { white-space: nowrap; }
.compat td:nth-child(2):not(:empty)::before, .compat-ratings button[class]::before {
  content: '';
  display: inline-block;
  width: 8px;
  height: 8px;
  margin-right: 6px;
  background: var(--rating);
}
.perfect { --rating: #34a853; }
.great { --rating: #a4ed66; }
.playable { --rating: #f2cf4a; }
.poor { --rating: #ff6b6b; }
.untested { --rating: #6b6b73; }
.compat td.untested { color: var(--vp-c-text-3); }

.compat-foot { border-top: 1px solid var(--vp-c-divider); color: var(--vp-c-text-2); }
.compat-foot > span { flex: 1 1 160px; }
.compat select { padding: 1px 4px; border: 1px solid var(--vp-c-divider); background: var(--vp-c-bg); appearance: auto; }
.compat nav { display: flex; }
.compat nav > * { min-width: 24px; padding: 2px 4px; text-align: center; }
.compat nav button[aria-current] { background: var(--vp-c-brand-soft); color: var(--vp-c-brand-1); font-weight: 600; }

/* narrow screens: game, version and rating share a line, with any notes beneath */
@media (max-width: 640px) {
  .compat table, .compat thead, .compat tbody { display: block; }
  .compat tr { display: grid; grid-template-columns: 1fr 52px 82px; padding: 3px 0; }
  .compat th, .compat td { padding: 1px 10px; border: 0; }
  .compat thead tr { border-top: 1px solid var(--vp-c-divider); background: var(--vp-c-bg); }
  .compat th:nth-child(3), .compat td:nth-child(3) { grid-column: 2; grid-row: 1; padding: 1px 0; }
  .compat th:nth-child(2), .compat td:nth-child(2) { grid-column: 3; grid-row: 1; padding: 1px 0; }
  .compat th:last-child, .compat td:last-child:empty { display: none; }
  .compat td:last-child { grid-column: 1 / -1; width: auto; font-size: 12px; line-height: 17px; }
}
</style>
