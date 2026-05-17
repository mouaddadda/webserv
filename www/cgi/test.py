#!/usr/bin/env python3

import os
import sys
from datetime import datetime


print("Content-Type: text/html\r\n\r\n")


current_time = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
python_version = sys.version.split(' ')[0]
server_software = os.environ.get("SERVER_SOFTWARE", "WebServe/1.0 (C++98)")
request_method = os.environ.get("REQUEST_METHOD", "GET")


html_content = f"""<!DOCTYPE html>
<html lang="en" class="dark">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Python CGI | WebServe</title>
    <!-- Tailwind CSS -->
    <script src="https://cdn.tailwindcss.com"></script>
    <!-- Google Fonts: Inter -->
    <link href="https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700;800&display=swap" rel="stylesheet">
    <!-- Lucide Icons -->
    <script src="https://unpkg.com/lucide@latest"></script>

    <script>
        tailwind.config = {{
            darkMode: 'class',
            theme: {{
                extend: {{
                    fontFamily: {{
                        sans: ['Inter', 'sans-serif'],
                    }},
                    colors: {{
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
                    }}
                }}
            }}
        }}
    </script>
    <style>
        @layer base {{
            :root {{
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
            }}
            .dark {{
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
            }}
        }}
        body {{
            background-color: var(--background);
            color: var(--foreground);
            font-family: 'Inter', sans-serif;
        }}
        ::-webkit-scrollbar {{ width: 8px; }}
        ::-webkit-scrollbar-track {{ background: transparent; }}
        ::-webkit-scrollbar-thumb {{ background: hsl(var(--border)); border-radius: 4px; }}
        .dark ::-webkit-scrollbar-thumb {{ background: hsl(var(--muted)); }}
    </style>
</head>
<body class="min-h-screen bg-[hsl(var(--background))] text-[hsl(var(--foreground))] transition-colors duration-300 antialiased selection:bg-[hsl(var(--primary))] selection:text-[hsl(var(--primary-foreground))] flex flex-col">

    <!-- Top Navigation -->
    <nav class="sticky top-0 z-50 w-full border-b border-[hsl(var(--border))] bg-[hsl(var(--background))]/95 backdrop-blur supports-[backdrop-filter]:bg-[hsl(var(--background))]/60">
        <div class="container mx-auto px-4 h-14 flex items-center justify-between">
            <div class="flex items-center gap-4">
                <a href="/cgi/index.php" class="inline-flex items-center justify-center rounded-md text-sm font-medium transition-colors hover:bg-[hsl(var(--muted))] h-9 px-3 gap-2 border border-[hsl(var(--border))] text-[hsl(var(--muted-foreground))] hover:text-[hsl(var(--foreground))]">
                    <i data-lucide="arrow-left" class="w-4 h-4"></i> Back to Hub
                </a>
            </div>
            
            <div class="flex items-center gap-2 font-semibold tracking-tight text-lg">
                <i data-lucide="file-code-2" class="w-5 h-5 text-[hsl(var(--primary))]"></i>
                <span>Python Script</span>
            </div>
        </div>
    </nav>

    <!-- Main Content -->
    <main class="container mx-auto px-4 py-16 flex-1 flex flex-col items-center justify-center">
        
        <div class="w-full max-w-2xl">
            <!-- Dynamic Python Output Card -->
            <div class="rounded-xl border-2 border-blue-500/50 bg-[hsl(var(--card))] shadow-xl overflow-hidden">
                
                <!-- Card Header -->
                <div class="bg-blue-500/10 p-8 text-center border-b border-blue-500/20">
                    <div class="inline-flex items-center justify-center w-20 h-20 rounded-full bg-blue-500/20 text-blue-500 mb-4 shadow-sm ring-4 ring-blue-500/10">
                        <i data-lucide="check-circle-2" class="w-10 h-10"></i>
                    </div>
                    <h2 class="text-3xl font-bold tracking-tight text-[hsl(var(--foreground))] mb-2">
                        Python Executed Successfully!
                    </h2>
                </div>

                <!-- Environment Variables / Stats -->
                <div class="p-8 space-y-6">
                    <h3 class="font-semibold text-lg border-b border-[hsl(var(--border))] pb-2 mb-4">CGI Environment Report</h3>
                    
                    <div class="grid grid-cols-1 sm:grid-cols-2 gap-4">
                        <div class="space-y-1">
                            <p class="text-sm font-medium text-[hsl(var(--muted-foreground))]">Server Software</p>
                            <p class="font-mono font-medium">{server_software}</p>
                        </div>
                        <div class="space-y-1">
                            <p class="text-sm font-medium text-[hsl(var(--muted-foreground))]">Python Version</p>
                            <p class="font-mono font-medium text-blue-500">{python_version}</p>
                        </div>
                        <div class="space-y-1">
                            <p class="text-sm font-medium text-[hsl(var(--muted-foreground))]">Request Method</p>
                            <p class="font-mono font-medium">{request_method}</p>
                        </div>
                        <div class="space-y-1">
                            <p class="text-sm font-medium text-[hsl(var(--muted-foreground))]">Execution Time</p>
                            <p class="font-mono font-medium">{current_time}</p>
                        </div>
                    </div>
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
        window.onload = () => {{
            const cookies = document.cookie.split(';');
            let theme = 'dark'; // default
            
            for (let c of cookies) {{
                const [key, val] = c.trim().split('=');
                if (key === 'theme') {{
                    theme = val;
                }}
            }}

            if (theme === 'light') {{
                document.documentElement.classList.remove('dark');
            }} else {{
                document.documentElement.classList.add('dark');
            }}
        }};
    </script>
</body>
</html>"""

print(html_content)
