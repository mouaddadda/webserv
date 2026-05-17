<?php
$serverTime = date("Y-m-d H:i:s");
$phpVersion = phpversion();
$software = $_SERVER['SERVER_SOFTWARE'] ?? 'WebServe/1.0 (C++98)';
?>

<!DOCTYPE html>
<html lang="en" class="dark">

<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>WebServe | CGI Hub</title>
  <!-- Tailwind CSS -->
  <script src="https://cdn.tailwindcss.com"></script>
  <!-- Google Fonts: Inter -->
  <link href="https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700;800&display=swap" rel="stylesheet">
  <!-- Lucide Icons -->
  <script src="https://unpkg.com/lucide@latest"></script>

  <script>
    tailwind.config = {
      darkMode: 'class',
      theme: {
        extend: {
          fontFamily: {
            sans: ['Inter', 'sans-serif'],
          },
          colors: {
            background: 'hsl(var(--background))',
            foreground: 'hsl(var(--foreground))',
            card: 'hsl(var(--card))',
            'card-foreground': 'hsl(var(--card-foreground))',
            border: 'hsl(var(--border))',
            input: 'hsl(var(--input))',
            primary: 'hsl(var(--primary))',
            'primary-foreground': 'hsl(var(--primary-foreground))',
            muted: 'hsl(var(--muted))',
            'muted-foreground': 'hsl(var(--muted-foreground))',
            ring: 'hsl(var(--primary))',
          }
        }
      }
    }
  </script>
  <style>
    /* Exact same White, Black, & Smooth Blue Variables */
    @layer base {
      :root {
        --background: 0 0% 100%;
        --foreground: 0 0% 0%;
        --card: 0 0% 100%;
        --card-foreground: 0 0% 0%;
        --border: 220 13% 91%;
        --input: 220 13% 91%;
        --primary: 221 83% 53%;
        --primary-foreground: 0 0% 100%;
        --muted: 220 14% 96%;
        --muted-foreground: 220 9% 46%;
      }

      .dark {
        --background: 0 0% 2%;
        --foreground: 0 0% 100%;
        --card: 0 0% 5%;
        --card-foreground: 0 0% 100%;
        --border: 0 0% 15%;
        --input: 0 0% 15%;
        --primary: 217 91% 60%;
        --primary-foreground: 0 0% 100%;
        --muted: 0 0% 12%;
        --muted-foreground: 0 0% 65%;
      }
    }

    body {
      background-color: var(--background);
      color: var(--foreground);
      font-family: 'Inter', sans-serif;
    }

    ::-webkit-scrollbar {
      width: 8px;
    }

    ::-webkit-scrollbar-track {
      background: transparent;
    }

    ::-webkit-scrollbar-thumb {
      background: hsl(var(--border));
      border-radius: 4px;
    }

    .dark ::-webkit-scrollbar-thumb {
      background: hsl(var(--muted));
    }
  </style>
</head>

<body class="min-h-screen bg-[hsl(var(--background))] text-[hsl(var(--foreground))] transition-colors duration-300 antialiased selection:bg-[hsl(var(--primary))] selection:text-[hsl(var(--primary-foreground))] flex flex-col">

  <!-- Top Navigation -->
  <nav class="sticky top-0 z-50 w-full border-b border-[hsl(var(--border))] bg-[hsl(var(--background))]/95 backdrop-blur supports-[backdrop-filter]:bg-[hsl(var(--background))]/60">
    <div class="container mx-auto px-4 h-14 flex items-center justify-between">
      <div class="flex items-center gap-4">
        <a href="/" class="inline-flex items-center justify-center rounded-md text-sm font-medium transition-colors hover:bg-[hsl(var(--muted))] h-9 px-3 gap-2 border border-[hsl(var(--border))] text-[hsl(var(--muted-foreground))] hover:text-[hsl(var(--foreground))]">
          <i data-lucide="arrow-left" class="w-4 h-4"></i> Dashboard
        </a>
      </div>

      <div class="flex items-center gap-2 font-semibold tracking-tight text-lg">
        <i data-lucide="terminal-square" class="w-5 h-5 text-[hsl(var(--primary))]"></i>
        <span>CGI Execution Hub</span>
      </div>
    </div>
  </nav>

  <!-- Main Content -->
  <main class="container mx-auto px-4 py-12 flex flex-col items-center">

    <!-- Header Info -->
    <div class="w-full max-w-5xl mb-10 text-center space-y-4">
      <h1 class="text-4xl font-bold tracking-tight">CGI Testing Environment</h1>
      <div class="inline-flex items-center gap-4 bg-[hsl(var(--muted))]/50 border border-[hsl(var(--border))] rounded-full px-4 py-1.5 text-xs font-mono mt-4">
        <span class="flex items-center gap-1.5"><i data-lucide="clock" class="w-3.5 h-3.5 text-[hsl(var(--primary))]"></i> <?php echo $serverTime; ?></span>
        <span class="text-[hsl(var(--border))]">|</span>
        <span class="flex items-center gap-1.5"><i data-lucide="server" class="w-3.5 h-3.5 text-[hsl(var(--primary))]"></i> <?php echo $software; ?></span>
        <span class="text-[hsl(var(--border))]">|</span>
        <span class="flex items-center gap-1.5"><i data-lucide="code" class="w-3.5 h-3.5 text-[hsl(var(--primary))]"></i> PHP v<?php echo $phpVersion; ?></span>
      </div>
    </div>

    <!-- Testing Grid -->
    <div class="grid grid-cols-1 md:grid-cols-2 gap-6 w-full max-w-5xl">

      <!-- Standard Python Test -->
      <div class="rounded-xl border border-[hsl(var(--border))] bg-[hsl(var(--card))] text-[hsl(var(--card-foreground))] shadow-sm flex flex-col hover:border-[hsl(var(--primary))] transition-colors">
        <div class="flex flex-col space-y-1.5 p-6 pb-4">
          <h3 class="font-semibold text-lg flex items-center gap-2">
            <i data-lucide="file-code-2" class="w-5 h-5 text-blue-500"></i>
            Python Script
          </h3>
          <p class="text-sm text-[hsl(var(--muted-foreground))]">Execute a standard Python (.py) script. Tests if your server routes the correct binary (e.g., <code class="bg-[hsl(var(--background))] px-1 rounded border border-[hsl(var(--border))]">/usr/bin/python3</code>).</p>
        </div>
        <div class="p-6 pt-0 flex-1 flex flex-col justify-end">
          <a href="/cgi/test.py" class="inline-flex items-center justify-center whitespace-nowrap rounded-md text-sm font-medium transition-colors bg-[hsl(var(--primary))] text-[hsl(var(--primary-foreground))] hover:opacity-90 h-10 px-4 w-full gap-2">
            <i data-lucide="play" class="w-4 h-4"></i> Run test.py
          </a>
        </div>
      </div>

      <!-- Standard Bash Test -->
      <div class="rounded-xl border border-[hsl(var(--border))] bg-[hsl(var(--card))] text-[hsl(var(--card-foreground))] shadow-sm flex flex-col hover:border-[hsl(var(--primary))] transition-colors">
        <div class="flex flex-col space-y-1.5 p-6 pb-4">
          <h3 class="font-semibold text-lg flex items-center gap-2">
            <i data-lucide="terminal" class="w-5 h-5 text-gray-500 dark:text-gray-400"></i>
            Bash Script
          </h3>
          <p class="text-sm text-[hsl(var(--muted-foreground))]">Execute a standard Bash (.sh) script. Validates environment variable passing and standard output reading.</p>
        </div>
        <div class="p-6 pt-0 flex-1 flex flex-col justify-end">
          <a href="/cgi/test.sh" class="inline-flex items-center justify-center whitespace-nowrap rounded-md text-sm font-medium transition-colors bg-[hsl(var(--primary))] text-[hsl(var(--primary-foreground))] hover:opacity-90 h-10 px-4 w-full gap-2">
            <i data-lucide="play" class="w-4 h-4"></i> Run test.sh
          </a>
        </div>
      </div>

      <!-- PHP Timeout Test -->
      <div class="rounded-xl border border-[hsl(var(--border))] bg-[hsl(var(--card))] text-[hsl(var(--card-foreground))] shadow-sm flex flex-col hover:border-[hsl(var(--primary))] transition-colors">
        <div class="flex flex-col space-y-1.5 p-6 pb-4">
          <h3 class="font-semibold text-lg flex items-center gap-2">
            <i data-lucide="clock" class="w-5 h-5 text-purple-500"></i>
            PHP Timeout
          </h3>
          <p class="text-sm text-[hsl(var(--muted-foreground))]">Execute a delayed PHP (.php) script. Validates process termination and <code class="bg-[hsl(var(--background))] px-1 rounded border border-[hsl(var(--border))]">504 Gateway Timeout</code> handling.</p>
        </div>
        <div class="p-6 pt-0 flex-1 flex flex-col justify-end">
          <a href="/cgi/timeout.php" class="inline-flex items-center justify-center whitespace-nowrap rounded-md text-sm font-medium transition-colors bg-[hsl(var(--primary))] text-[hsl(var(--primary-foreground))] hover:opacity-90 h-10 px-4 w-full gap-2">
            <i data-lucide="play" class="w-4 h-4"></i> Run timeout.php
          </a>
        </div>
      </div>

      <!-- Python Timeout Test -->
      <div class="rounded-xl border border-[hsl(var(--border))] bg-[hsl(var(--card))] text-[hsl(var(--card-foreground))] shadow-sm flex flex-col hover:border-[hsl(var(--primary))] transition-colors">
        <div class="flex flex-col space-y-1.5 p-6 pb-4">
          <h3 class="font-semibold text-lg flex items-center gap-2">
            <i data-lucide="timer-reset" class="w-5 h-5 text-teal-500"></i>
            Python Timeout
          </h3>
          <p class="text-sm text-[hsl(var(--muted-foreground))]">Execute an infinite Python (.py) loop. Validates multiplexer stability and ensures the socket connection safely drops.</p>
        </div>
        <div class="p-6 pt-0 flex-1 flex flex-col justify-end">
          <a href="/cgi/timeout.py" class="inline-flex items-center justify-center whitespace-nowrap rounded-md text-sm font-medium transition-colors bg-[hsl(var(--primary))] text-[hsl(var(--primary-foreground))] hover:opacity-90 h-10 px-4 w-full gap-2">
            <i data-lucide="play" class="w-4 h-4"></i> Run timeout.py
          </a>
        </div>
      </div>

    </div>
  </main>

  <script>
    // Initialize Lucide Icons
    lucide.createIcons();

    // ----------------------------------------------------
    // THEME COOKIE READER
    // ----------------------------------------------------
    window.onload = () => {
      const cookies = document.cookie.split(';');
      let theme = 'dark'; // default

      for (let c of cookies) {
        const [key, val] = c.trim().split('=');
        if (key === 'theme') {
          theme = val;
        }
      }

      if (theme === 'light') {
        document.documentElement.classList.remove('dark');
      } else {
        document.documentElement.classList.add('dark');
      }
    };
  </script>
</body>

</html>
