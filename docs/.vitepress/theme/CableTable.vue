<!-- Dreamcast controller cable pinout, styled like PinTable.vue -->
<script setup lang="ts">
// pin numbers as drawn in public/images/plug.png
const pins = [
  [1, 'Maple A'],
  [2, '+5V'],
  [3, 'GND'],
  [4, 'GND'],
  [5, 'Maple B'],
] as const
</script>

<template>
  <div class="cable-table">
    <table>
      <thead>
        <tr><th>Pin</th><th>Signal</th></tr>
      </thead>
      <tbody>
        <tr v-for="[pin, name] in pins" :key="pin">
          <td>{{ pin }}</td>
          <td>{{ name }}</td>
        </tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped>
.cable-table {
  max-width: 340px;
  margin: 16px 0 32px;
  padding: 16px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-soft);
}
.cable-table table {
  display: table;
  width: 100%;
  margin: 0;
  font-size: 14px;
}
.cable-table th, .cable-table td {
  padding: 4px 8px;
  text-align: left;
}
.cable-table :is(th, td):first-child {
  width: 3.5em;
  text-align: center;
  font-family: var(--vp-font-family-mono);
}
</style>
