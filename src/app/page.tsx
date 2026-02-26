export default function Home() {
  return (
    <main className="min-h-screen bg-neutral-950 text-white font-[family-name:var(--font-geist-sans)]">
      {/* Navigation */}
      <nav className="fixed top-0 left-0 right-0 z-50 backdrop-blur-md bg-neutral-950/70 border-b border-white/5">
        <div className="max-w-6xl mx-auto px-6 h-16 flex items-center justify-between">
          <div className="flex items-center gap-2">
            <div className="w-8 h-8 rounded-lg bg-gradient-to-br from-violet-500 to-fuchsia-500 flex items-center justify-center text-sm font-bold">
              K
            </div>
            <span className="font-semibold text-lg">Kilo</span>
          </div>
          <div className="hidden md:flex items-center gap-8 text-sm text-neutral-400">
            <a href="#features" className="hover:text-white transition-colors">
              Features
            </a>
            <a href="#how-it-works" className="hover:text-white transition-colors">
              How It Works
            </a>
            <a href="#cta" className="hover:text-white transition-colors">
              Get Started
            </a>
          </div>
          <a
            href="#cta"
            className="px-4 py-2 text-sm font-medium rounded-full bg-white text-neutral-950 hover:bg-neutral-200 transition-colors"
          >
            Get Started
          </a>
        </div>
      </nav>

      {/* Hero Section */}
      <section className="relative pt-32 pb-20 px-6 overflow-hidden">
        {/* Background glow effects */}
        <div className="absolute top-20 left-1/2 -translate-x-1/2 w-[600px] h-[600px] bg-violet-500/20 rounded-full blur-[128px] pointer-events-none" />
        <div className="absolute top-40 left-1/3 w-[400px] h-[400px] bg-fuchsia-500/10 rounded-full blur-[100px] pointer-events-none" />

        <div className="relative max-w-4xl mx-auto text-center">
          <div className="inline-flex items-center gap-2 px-4 py-1.5 rounded-full border border-white/10 bg-white/5 text-sm text-neutral-300 mb-8">
            <span className="w-2 h-2 rounded-full bg-emerald-400 animate-pulse" />
            Now with AI-powered development
          </div>

          <h1 className="text-5xl sm:text-6xl md:text-7xl font-bold tracking-tight leading-[1.1] mb-6">
            Build something{" "}
            <span className="bg-gradient-to-r from-violet-400 via-fuchsia-400 to-pink-400 bg-clip-text text-transparent">
              extraordinary
            </span>
          </h1>

          <p className="text-lg sm:text-xl text-neutral-400 max-w-2xl mx-auto mb-10 leading-relaxed">
            A modern, minimal foundation for your next web project. Powered by
            Next.js, TypeScript, and Tailwind CSS — ready to become anything you
            imagine.
          </p>

          <div className="flex flex-col sm:flex-row items-center justify-center gap-4">
            <a
              href="#cta"
              className="group px-8 py-3.5 rounded-full bg-gradient-to-r from-violet-600 to-fuchsia-600 text-white font-medium hover:from-violet-500 hover:to-fuchsia-500 transition-all shadow-lg shadow-violet-500/25 hover:shadow-violet-500/40"
            >
              Start Building
              <span className="inline-block ml-2 group-hover:translate-x-1 transition-transform">
                →
              </span>
            </a>
            <a
              href="#features"
              className="px-8 py-3.5 rounded-full border border-white/10 text-neutral-300 font-medium hover:bg-white/5 hover:border-white/20 transition-all"
            >
              Learn More
            </a>
          </div>
        </div>

        {/* Code preview card */}
        <div className="relative max-w-2xl mx-auto mt-20">
          <div className="rounded-2xl border border-white/10 bg-neutral-900/80 backdrop-blur-sm overflow-hidden shadow-2xl shadow-black/50">
            <div className="flex items-center gap-2 px-4 py-3 border-b border-white/5">
              <div className="w-3 h-3 rounded-full bg-red-500/80" />
              <div className="w-3 h-3 rounded-full bg-yellow-500/80" />
              <div className="w-3 h-3 rounded-full bg-green-500/80" />
              <span className="ml-2 text-xs text-neutral-500 font-[family-name:var(--font-geist-mono)]">
                page.tsx
              </span>
            </div>
            <div className="p-6 text-sm font-[family-name:var(--font-geist-mono)] text-neutral-300 leading-relaxed">
              <div>
                <span className="text-fuchsia-400">export default</span>{" "}
                <span className="text-violet-400">function</span>{" "}
                <span className="text-emerald-400">Home</span>
                <span className="text-neutral-500">() {"{"}</span>
              </div>
              <div className="ml-4">
                <span className="text-fuchsia-400">return</span>{" "}
                <span className="text-neutral-500">(</span>
              </div>
              <div className="ml-8">
                <span className="text-neutral-500">&lt;</span>
                <span className="text-sky-400">main</span>
                <span className="text-neutral-500">&gt;</span>
              </div>
              <div className="ml-12 text-amber-300">
                ✨ Your amazing app goes here
              </div>
              <div className="ml-8">
                <span className="text-neutral-500">&lt;/</span>
                <span className="text-sky-400">main</span>
                <span className="text-neutral-500">&gt;</span>
              </div>
              <div className="ml-4">
                <span className="text-neutral-500">);</span>
              </div>
              <div>
                <span className="text-neutral-500">{"}"}</span>
              </div>
            </div>
          </div>
        </div>
      </section>

      {/* Features Section */}
      <section id="features" className="py-24 px-6">
        <div className="max-w-6xl mx-auto">
          <div className="text-center mb-16">
            <h2 className="text-3xl sm:text-4xl font-bold mb-4">
              Everything you need to{" "}
              <span className="bg-gradient-to-r from-violet-400 to-fuchsia-400 bg-clip-text text-transparent">
                ship fast
              </span>
            </h2>
            <p className="text-neutral-400 text-lg max-w-xl mx-auto">
              A carefully curated stack of modern tools, ready for you to build
              on.
            </p>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6">
            {[
              {
                icon: "⚡",
                title: "Next.js 16",
                description:
                  "The latest React framework with App Router, Server Components, and streaming built in.",
                gradient: "from-violet-500/20 to-violet-500/0",
              },
              {
                icon: "🛡️",
                title: "TypeScript",
                description:
                  "Full type safety with strict mode enabled. Catch bugs before they reach production.",
                gradient: "from-sky-500/20 to-sky-500/0",
              },
              {
                icon: "🎨",
                title: "Tailwind CSS 4",
                description:
                  "Utility-first styling with the latest v4 engine. Beautiful designs, zero CSS files.",
                gradient: "from-fuchsia-500/20 to-fuchsia-500/0",
              },
              {
                icon: "🚀",
                title: "Bun Runtime",
                description:
                  "Blazing fast package management and runtime. Install dependencies in seconds.",
                gradient: "from-amber-500/20 to-amber-500/0",
              },
              {
                icon: "🧩",
                title: "Recipe System",
                description:
                  "Add databases, auth, and more with pre-built recipes. Extend without the hassle.",
                gradient: "from-emerald-500/20 to-emerald-500/0",
              },
              {
                icon: "🤖",
                title: "AI-Ready",
                description:
                  "Built-in memory bank for AI assistants. Context that persists across sessions.",
