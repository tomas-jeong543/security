
<?php
$conn = mysqli_connect("localhost", "root", "mysqljokka@tk$$56", "opentutorial");
$sql = "SELECT * FROM topic";
$result = mysqli_query($conn, $sql);
$list = '';
while ($row = mysqli_fetch_array($result)) {
    //<li><a href=\"index.php?id=19">MYSQL</a></li>
    $list = $list . "<li><a href=\"index.php?id={$row['id']}\">{$row['title']}</a></li>";
}

$article = array(
    'title' => 'Welcome',
    'description' => 'Hello, web'
);

if (isset($_GET['id'])) {

    $sql = "SELECT * FROM topic WHERE id = {$_GET['id']}";
    $result = mysqli_query($conn, $sql);
    $row = mysqli_fetch_array($result);
    $article = array(
        'title' => $row['title'],
        'description' => $row['description'],
        $article['title'] = $row['title'],
        $article['description'] = $row['description']
    );
}

?>
<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>WEB</title>
</head>

<body>
    <h1><a href="index.php">WEB</a></h1>
    <ol>
        <?php
        echo $list;
        ?>
    </ol>
    <a href="create.php">create</a>
    <h2><?= $article['title'] ?></h2>
    <?= $article['description'] ?>
</body>

</html>