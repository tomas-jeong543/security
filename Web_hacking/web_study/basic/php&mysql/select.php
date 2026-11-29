<?php
$conn = mysqli_connect("localhost", "root", "mysqljokka@tk$$56", "opentutorial");
// 1 row
echo "<h1> single row </h1>";
$sql = "SELECT * FROM topic WHERE id = 13";
$result = mysqli_query($conn, $sql);
#var_dump($result->num_rows);
$row = mysqli_fetch_array($result);
#print_r($row);
echo '<h1>' . $row['title'] . '</h1>';
echo $row['description'];

// all row

echo "<h1> multi row </h1>";


$sql = "SELECT * FROM topic";
$result = mysqli_query($conn, $sql);

while ($row = mysqli_fetch_array($result)) {
    echo '<h1>' . $row['title'] . '</h1>';
    echo $row['description'];
}
