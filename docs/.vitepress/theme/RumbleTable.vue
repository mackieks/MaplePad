<!-- rumble drive circuit wiring, styled like OledTable.vue -->
<template>
  <div class="signal-table">
    <table>
      <thead>
        <tr><th>Signal</th><th>RP2040 / RP2350A</th><th>RP2350B</th></tr>
      </thead>
      <tbody>
        <tr><td>+5V (motor)</td><td>+5V</td><td>+5V</td></tr>
        <tr><td>GND (FET source)</td><td>GND</td><td>GND</td></tr>
        <tr><td>Rumble PWM (FET gate)</td><td>GP21</td><td>GP26</td></tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped src="./signal-table.css"></style>
