<script setup lang="ts">
import { computed, ref } from 'vue'
import { withBase } from 'vitepress'

// images are public/images/pinouts/<board>-<personality>-pinout.png
const props = defineProps<{ board: string; title: string; panther?: boolean; oled?: boolean; analog?: boolean; rumble?: boolean; mic?: boolean; rtc?: boolean; turbo?: boolean; page?: boolean; input?: boolean }>()

// OLED, analog, rumble, mic, clock, turbo, page button and input activity wiring don't change with personality, so those diagrams have no tabs
const single = computed(() => props.oled ? 'oled' : props.analog ? 'analog' : props.rumble ? 'rumble' : props.mic ? 'mic' : props.rtc ? 'rtc' : props.turbo ? 'turbo' : props.page ? 'page' : props.input ? 'input' : '')
const personalities = computed(() => single.value ? [{ name: single.value, file: single.value }] : [
  { name: 'HKT-7700', file: 'hkt-7700' },
  { name: 'HKT-7300', file: 'hkt-7300' },
  { name: 'HKT-7500', file: 'hkt-7500' },
  { name: "Pop'n Music", file: 'popn-music' },
  ...(props.panther ? [{ name: 'PantherDC', file: 'pantherdc' }] : []),
])

const index = ref(0)
const current = computed(() => personalities.value[index.value])
const src = computed(() => withBase(`/images/pinouts/${props.board}-${current.value.file}-pinout.png`))
</script>

<template>
  <div class="pinouts">
    <div class="pinouts-title">{{ title }}</div>
    <div v-if="!single" class="pinouts-tabs" role="tablist">
      <button
        v-for="(p, i) in personalities" :key="p.file" type="button" role="tab"
        :aria-selected="i === index" @click="index = i"
      >{{ p.name }}</button>
    </div>
    <a :href="src" target="_blank" rel="noreferrer">
      <img :src="src" :alt="`${title} ${current.name} pinout`">
    </a>
  </div>
</template>

<style scoped>
.pinouts {
  margin: 16px 0 32px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-soft);
}
.pinouts-title {
  padding: 10px 20px 2px;
  font-size: 14px;
  font-weight: 600;
}
.pinouts-tabs {
  display: flex;
  flex-wrap: wrap;
  padding: 0 8px;
  border-bottom: 1px solid var(--vp-c-divider);
}
.pinouts-tabs button {
  padding: 6px 12px;
  margin-bottom: -1px;
  border-bottom: 2px solid transparent;
  font-size: 13px;
  font-weight: 500;
  color: var(--vp-c-text-2);
  transition: color 0.2s, border-color 0.2s;
}
.pinouts-tabs button:hover { color: var(--vp-c-text-1); }
.pinouts-tabs button[aria-selected='true'] {
  color: var(--vp-c-brand-1);
  border-bottom-color: var(--vp-c-brand-1);
}
.pinouts img {
  display: block;
  width: 100%;
  height: auto;
  padding: 12px;
}
</style>
