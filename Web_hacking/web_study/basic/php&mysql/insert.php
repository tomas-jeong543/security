<?php
$conn = mysqli_connect("localhost", "root", "mysqljokka@tk$$56", "opentutorial");
$sql = "INSERT INTO topic (title,description, created) VALUE(
    'MYSQL', 'MYSQL is ..', NOW()
)";


$result = mysqli_query($conn, $sql);
if ($result == false) {
    echo mysqli_error($conn);
}
