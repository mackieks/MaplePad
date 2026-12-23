<!-- OLED module to MCU wiring, styled like PinTable.vue -->
<script setup lang="ts">
import { computed, ref } from 'vue'

// rows are [module pin, RP2040 / RP2350A, RP2350B], or [module pin, any MCU] when the wiring is the same
const oleds = [
  {
    name: 'SSD1306 I²C Mono',
    pins: [
      ['VCC', '3V3', '3V3'],
      ['GND', 'GND', 'GND'],
      ['SCL', 'GP25', 'GP31'],
      ['SDA', 'GP24', 'GP30'],
    ],
  },
  {
    name: 'SSD1331 SPI Color',
    pins: [
      ['VCC', '3V3'],
      ['GND', 'GND'],
      ['SCL', 'GP2'],
      ['SDA', 'GP3'],
      ['RES', 'GP4'],
      ['DC', 'GP5'],
      // the firmware drives no chip select, so the module's is tied low
      ['CS', 'GND'],
    ],
  },
]

const index = ref(0)

const columns = computed(() =>
  oleds[index.value].pins[0].length === 2 ? ['RP2040 / RP2350A / RP2350B'] : ['RP2040 / RP2350A', 'RP2350B'],
)
</script>

<template>
  <div class="signal-table">
    <div class="signal-tabs" role="tablist">
      <button
        v-for="(o, i) in oleds" :key="o.name" type="button" role="tab"
        :aria-selected="i === index" @click="index = i"
      >{{ o.name }}</button>
    </div>
    <table>
      <thead>
        <tr><th>OLED</th><th v-for="c in columns" :key="c">{{ c }}</th></tr>
      </thead>
      <tbody>
        <tr v-for="[pin, ...gpios] in oleds[index].pins" :key="pin">
          <td>{{ pin }}</td>
          <td v-for="(gpio, i) in gpios" :key="i">{{ gpio }}</td>
        </tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped src="./signal-table.css"></style>
