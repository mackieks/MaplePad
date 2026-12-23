<!-- RTC and buzzer wiring, styled like OledTable.vue -->
<script setup lang="ts">
import { ref } from 'vue'

// rows are [part pin, RP2040 / RP2350A, RP2350B]
const parts = [
  {
    name: 'RV-3028-C7 RTC',
    pins: [
      ['VCC', '3V3', '3V3'],
      ['GND', 'GND', 'GND'],
      ['SCL', 'GP25', 'GP31'],
      ['SDA', 'GP24', 'GP30'],
      ['INT', 'Not connected', 'Not connected'],
    ],
  },
  {
    name: 'Passive Buzzer',
    pins: [
      ['+', 'GP22', 'GP28'],
      ['−', 'GND', 'GND'],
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
