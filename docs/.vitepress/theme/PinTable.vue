<script setup lang="ts">
import { computed, ref } from 'vue'

// GPIO numbers for each board and controller personality
type Pin = [gpio: number, name: string, optional?: boolean]
type Personality = { name: string; inputs: Pin[] }
type Board = { name: string; personalities: Personality[]; peripherals: Pin[] }

const optional = (pins: Pin[]): Pin[] => pins.map(([gpio, name]) => [gpio, name, true])

const face40: Pin[] = [[6, 'A'], [7, 'B'], [8, 'X'], [9, 'Y']]
const dpad40: Pin[] = [[10, 'D-pad Up'], [11, 'D-pad Down'], [12, 'D-pad Left'], [13, 'D-pad Right'], [14, 'Start']]
const stick40: Pin[] = [[26, 'Stick X'], [27, 'Stick Y']]

const face50: Pin[] = [[6, 'A'], [7, 'B'], [8, 'X'], [9, 'Y']]
const c50: Pin = [10, 'C']
const z50: Pin = [11, 'Z']
const d50: Pin = [12, 'D']
const dpad50: Pin[] = [[13, 'D-pad Up'], [14, 'D-pad Down'], [15, 'D-pad Left'], [16, 'D-pad Right']]
const dpad2: Pin[] = [[17, 'D-pad 2 Up'], [18, 'D-pad 2 Down'], [19, 'D-pad 2 Left'], [20, 'D-pad 2 Right']]
const start50: Pin = [21, 'Start']
const triggers50: Pin[] = [[40, 'Left Trigger'], [41, 'Right Trigger']]
const stick50: Pin[] = [[43, 'Stick X'], [42, 'Stick Y']]
const stick2: Pin[] = [[44, 'Stick 2 X'], [45, 'Stick 2 Y']]

const boards: Board[] = [
  {
    name: 'RP2040 / RP2350A',
    personalities: [
      { name: 'HKT-7700', inputs: [...face40, ...dpad40, ...stick40, [28, 'Left Trigger'], [29, 'Right Trigger']] },
      { name: 'HKT-7300', inputs: [...face40, [28, 'C'], [29, 'Z'], ...dpad40, ...optional(stick40)] },
      { name: 'HKT-7500', inputs: [...face40, [23, 'D'], ...dpad40, [26, 'D-pad 2 Up'], [27, 'D-pad 2 Down'], [28, 'D-pad 2 Left'], [29, 'D-pad 2 Right']] },
      { name: "Pop'n Music", inputs: [...face40, [28, 'C'], ...dpad40] },
    ],
    peripherals: [
      [0, 'Maple A'], [1, 'Maple B'],
      [2, 'OLED SCL'], [3, 'OLED SDA'], [4, 'OLED RST'], [5, 'OLED DC'],
      [15, 'Mic SCK'], [16, 'Mic WS'], [17, 'Mic SD'],
      [18, 'Page Button'], [19, 'Turbo Button'], [20, 'Input Activity'],
      [21, 'Rumble PWM'], [22, 'Buzzer'],
      [24, 'I2C / RTC SDA'], [25, 'I2C / RTC SCL'],
    ],
  },
  {
    name: 'RP2350B',
    personalities: [
      { name: 'HKT-7700', inputs: [...face50, ...dpad50, start50, ...triggers50, ...stick50, ...optional(stick2)] },
      { name: 'HKT-7300', inputs: [...face50, c50, z50, ...dpad50, start50, ...optional(stick50)] },
      { name: 'HKT-7500', inputs: [...face50, d50, ...dpad50, ...dpad2, start50, ...optional([...stick50, ...stick2])] },
      { name: "Pop'n Music", inputs: [...face50, c50, ...dpad50, start50] },
      { name: 'PantherDC', inputs: [...face50, c50, z50, d50, ...dpad50, ...dpad2, start50, ...triggers50, ...stick50, ...stick2] },
    ],
    peripherals: [
      [0, 'Maple A'], [1, 'Maple B'],
      [2, 'OLED SCL'], [3, 'OLED SDA'], [4, 'OLED RST'], [5, 'OLED DC'],
      [22, 'Mic SCK'], [23, 'Mic WS'], [24, 'Mic SD'],
      [26, 'Rumble PWM'], [28, 'Buzzer'],
      [30, 'I2C / RTC SDA'], [31, 'I2C / RTC SCL'],
      [32, 'Page Button'], [33, 'Turbo Button'], [34, 'Input Activity'],
    ],
  },
]

const boardIndex = ref(0)
const personalityName = ref('HKT-7700')

const board = computed(() => boards[boardIndex.value])
// keep the chosen personality when switching boards, if that board has it
const personality = computed(
  () => board.value.personalities.find(p => p.name === personalityName.value) ?? board.value.personalities[0],
)

const byGpio = (pins: Pin[]) => [...pins].sort((a, b) => a[0] - b[0])
const tables = computed(() => [
  { title: 'Controller', pins: byGpio(personality.value.inputs) },
  { title: 'Peripherals', pins: byGpio(board.value.peripherals) },
])
</script>

<template>
  <div class="pin-table">
    <div class="pin-tabs" role="tablist">
      <button
        v-for="(b, i) in boards" :key="b.name" type="button" role="tab"
        :aria-selected="i === boardIndex" @click="boardIndex = i"
      >{{ b.name }}</button>
    </div>
    <div class="pin-tabs pin-subtabs" role="tablist">
      <button
        v-for="p in board.personalities" :key="p.name" type="button" role="tab"
        :aria-selected="p.name === personality.name" @click="personalityName = p.name"
      >{{ p.name }}</button>
    </div>
    <div class="pin-columns">
      <table v-for="t in tables" :key="t.title">
        <thead>
          <tr><th>GPIO</th><th>{{ t.title }}</th></tr>
        </thead>
        <tbody>
          <tr v-for="[gpio, name, isOptional] in t.pins" :key="gpio">
            <td>{{ gpio }}</td>
            <td>{{ name }} <small v-if="isOptional">optional</small></td>
          </tr>
        </tbody>
      </table>
    </div>
  </div>
</template>

<style scoped>
.pin-table {
  margin: 16px 0 32px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-soft);
}
.pin-tabs {
  display: flex;
  flex-wrap: wrap;
  padding: 0 8px;
  border-bottom: 1px solid var(--vp-c-divider);
}
.pin-tabs button {
  padding: 8px 12px;
  margin-bottom: -1px;
  border-bottom: 2px solid transparent;
  font-size: 14px;
  font-weight: 600;
  color: var(--vp-c-text-2);
  transition: color 0.2s, border-color 0.2s;
}
.pin-tabs button:hover { color: var(--vp-c-text-1); }
.pin-tabs button[aria-selected='true'] {
  color: var(--vp-c-text-1);
  border-bottom-color: var(--vp-c-brand-1);
}
.pin-subtabs button {
  padding: 6px 10px;
  font-size: 13px;
  font-weight: 500;
}
.pin-subtabs button[aria-selected='true'] { color: var(--vp-c-brand-1); }
.pin-columns {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 16px;
  align-items: start;
  padding: 16px;
}
.pin-columns table {
  display: table;
  width: 100%;
  margin: 0;
  font-size: 14px;
}
.pin-columns th, .pin-columns td {
  padding: 4px 8px;
  text-align: left;
}
.pin-columns :is(th, td):first-child {
  width: 3.5em;
  text-align: center;
  font-family: var(--vp-font-family-mono);
}
.pin-columns small {
  margin-left: 4px;
  color: var(--vp-c-text-3);
  font-style: italic;
}
@media (max-width: 560px) {
  .pin-columns { grid-template-columns: 1fr; }
}
</style>
