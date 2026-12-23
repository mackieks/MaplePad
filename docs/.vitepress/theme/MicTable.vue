<!-- I2S microphone wiring, styled like OledTable.vue -->
<template>
  <div class="signal-table">
    <table>
      <thead>
        <tr><th>Mic pin</th><th>RP2040 / RP2350A</th><th>RP2350B</th></tr>
      </thead>
      <tbody>
        <tr><td>VDD (3V)</td><td>3V3</td><td>3V3</td></tr>
        <tr><td>GND</td><td>GND</td><td>GND</td></tr>
        <tr><td>SCK (BCLK)</td><td>GP15</td><td>GP22</td></tr>
        <tr><td>WS (LRCL)</td><td>GP16</td><td>GP23</td></tr>
        <tr><td>SD (DOUT)</td><td>GP17</td><td>GP24</td></tr>
        <tr><td>L/R (SEL)</td><td>GND</td><td>GND</td></tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped src="./signal-table.css"></style>
