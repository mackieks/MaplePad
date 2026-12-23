<!-- turbo button wiring, styled like OledTable.vue -->
<template>
  <div class="signal-table">
    <table>
      <thead>
        <tr><th>Signal</th><th>RP2040 / RP2350A</th><th>RP2350B</th></tr>
      </thead>
      <tbody>
        <tr><td>Turbo Button</td><td>GP19</td><td>GP33</td></tr>
        <tr><td>GND</td><td>GND</td><td>GND</td></tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped src="./signal-table.css"></style>
