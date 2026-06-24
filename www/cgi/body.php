<?php

echo "<h2>POST Test</h2>";

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
  echo "<pre>";
  print_r($_POST);
  echo "</pre>";
} else {
?>
  <form method="post">
    <label>Name:</label>
    <input type="text" name="name">
    <br><br>

    <label>Email:</label>
    <input type="email" name="email">
    <br><br>

    <input type="submit" value="Send POST">
  </form>
<?php
}
?>