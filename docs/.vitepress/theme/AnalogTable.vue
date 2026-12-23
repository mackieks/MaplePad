<!-- analog stick and trigger wiring, styled like OledTable.vue -->
<script setup lang="ts">
import { ref } from 'vue'

// rows are [part pin, RP2040 / RP2350A, RP2350B]
const parts = [
  {
    name: 'Analog Sticks',
    pins: [
      ['VCC', '3V3', '3V3'],
      ['GND', 'GND', 'GND'],
      ['Stick X', 'GP26', 'GP43'],
      ['Stick Y', 'GP27', 'GP42'],
      ['Stick 2 X', '—', 'GP44'],
      ['Stick 2 Y', '—', 'GP45'],
    ],
  },
  {
    name: 'Triggers',
    pins: [
      ['VCC', '3V3', '3V3'],
      ['GND', 'GND', 'GND'],
      ['Left Trigger', 'GP28', 'GP40'],
      ['Right Trigger', 'GP29', 'GP41'],
    ],
  },
]

const index = ref(0)
</script>

<template>
  <div class="signal-table">
    <div class="signal-tabs" role="tablist">
      <button
        v-for="(p, i) in parts" :key="p.name" type="button" role="tab"
        :aria-selected="i === index" @click="index = i"
      >{{ p.name }}</button>
    </div>
    <table>
      <thead>
        <tr><th>Signal</th><th>RP2040 / RP2350A</th><th>RP2350B</th></tr>
      </thead>
      <tbody>
        <tr v-for="[pin, rp2040, rp2350b] in parts[index].pins" :key="pin">
          <td>{{ pin }}</td>
          <td>{{ rp2040 }}</td>
          <td>{{ rp2350b }}</td>
        </tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped src="./signal-table.css"></style>
